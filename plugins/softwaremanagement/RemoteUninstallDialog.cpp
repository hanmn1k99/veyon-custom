// SPDX-FileCopyrightText: 2026 Veyon Custom Contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSplitter>
#include <QTableWidget>
#include <QUuid>
#include <QVBoxLayout>

#include "Computer.h"
#include "RemoteUninstallDialog.h"
#include "SoftwareManagementPlugin.h"


RemoteUninstallDialog::RemoteUninstallDialog(SoftwareManagementPlugin& plugin,
											 const ComputerControlInterfaceList& targets,
											 QWidget* parent) :
	QDialog(parent),
	m_plugin(plugin),
	m_targets(targets)
{
	setWindowTitle(tr("Remote Software Uninstallation (%1 computers)").arg(targets.size()));
	resize(860, 600);

	auto* mainLayout = new QVBoxLayout(this);

	// Top bar: search + refresh
	auto* topRow = new QHBoxLayout();
	m_searchEdit = new QLineEdit(this);
	m_searchEdit->setPlaceholderText(tr("Filter software by name or publisher..."));
	m_refreshButton = new QPushButton(tr("Refresh List"), this);
	m_summaryLabel = new QLabel(tr("Querying %1 computers...").arg(targets.size()), this);

	topRow->addWidget(m_searchEdit, 1);
	topRow->addWidget(m_refreshButton);
	mainLayout->addLayout(topRow);
	mainLayout->addWidget(m_summaryLabel);

	auto* splitter = new QSplitter(Qt::Vertical, this);

	// Software list table
	m_softwareTable = new QTableWidget(0, 5, splitter);
	m_softwareTable->setHorizontalHeaderLabels({
		tr("Software Name"), tr("Version"), tr("Publisher"), tr("Type"), tr("Installed On")
	});
	m_softwareTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
	m_softwareTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
	m_softwareTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
	m_softwareTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
	m_softwareTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
	m_softwareTable->setSelectionBehavior(QAbstractItemView::SelectRows);
	m_softwareTable->setSelectionMode(QAbstractItemView::SingleSelection);
	m_softwareTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

	// Result status table
	m_resultTable = new QTableWidget(0, 4, splitter);
	m_resultTable->setHorizontalHeaderLabels({tr("Computer"), tr("Address"), tr("Status"), tr("Details")});
	m_resultTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
	m_resultTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
	m_resultTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
	m_resultTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
	m_resultTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

	for (const auto& target : m_targets)
	{
		const int row = m_resultTable->rowCount();
		m_resultTable->insertRow(row);
		m_resultTable->setItem(row, 0, new QTableWidgetItem(target->computer().displayName()));
		m_resultTable->setItem(row, 1, new QTableWidgetItem(target->computer().hostName()));
		m_resultTable->setItem(row, 2, new QTableWidgetItem(tr("Waiting...")));
		m_resultTable->setItem(row, 3, new QTableWidgetItem());
		m_resultRowByComputer.insert(target.data(), row);
	}

	splitter->setStretchFactor(0, 3);
	splitter->setStretchFactor(1, 2);
	mainLayout->addWidget(splitter, 1);

	// Bottom row: extra silent args + buttons
	auto* bottomRow = new QHBoxLayout();
	bottomRow->addWidget(new QLabel(tr("Extra silent flags (non-MSI):"), this));
	m_extraSilentArgsEdit = new QLineEdit(QStringLiteral("/S"), this);
	m_extraSilentArgsEdit->setMaximumWidth(200);
	bottomRow->addWidget(m_extraSilentArgsEdit);
	bottomRow->addStretch();

	m_uninstallButton = new QPushButton(tr("Uninstall Selected"), this);
	auto* closeButton = new QPushButton(tr("Close"), this);
	bottomRow->addWidget(m_uninstallButton);
	bottomRow->addWidget(closeButton);
	mainLayout->addLayout(bottomRow);

	connect(m_searchEdit, &QLineEdit::textChanged, this, &RemoteUninstallDialog::rebuildSoftwareTable);
	connect(m_refreshButton, &QPushButton::clicked, this, &RemoteUninstallDialog::refreshList);
	connect(m_uninstallButton, &QPushButton::clicked, this, &RemoteUninstallDialog::onUninstallClicked);
	connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);

	refreshList();
}



void RemoteUninstallDialog::onSoftwareListReceived(const ComputerControlInterface::Pointer& computer,
												   const QJsonArray& softwareList)
{
	QList<SoftwareEntry> entries;
	entries.reserve(softwareList.size());
	for (const auto& item : softwareList)
	{
		entries.append(SoftwareEntry::fromJson(item.toObject()));
	}

	m_softwareByComputer.insert(computer.data(), entries);

	const auto it = m_resultRowByComputer.constFind(computer.data());
	if (it != m_resultRowByComputer.constEnd())
	{
		m_resultTable->item(it.value(), 2)->setText(tr("Loaded (%1 apps)").arg(entries.size()));
	}

	m_summaryLabel->setText(tr("Loaded software lists from %1 / %2 computers.")
								.arg(m_softwareByComputer.size())
								.arg(m_targets.size()));

	rebuildSoftwareTable();
}



void RemoteUninstallDialog::onUninstallResultReceived(const ComputerControlInterface::Pointer& computer,
													  bool success,
													  int exitCode,
													  const QString& message)
{
	const auto it = m_resultRowByComputer.constFind(computer.data());
	if (it == m_resultRowByComputer.constEnd())
	{
		return;
	}

	const int row = it.value();
	m_resultTable->item(row, 2)->setText(success ? tr("Uninstalled") : tr("Failed (%1)").arg(exitCode));
	m_resultTable->item(row, 3)->setText(message);
}



void RemoteUninstallDialog::refreshList()
{
	m_softwareByComputer.clear();
	m_aggregated.clear();
	m_softwareTable->setRowCount(0);
	m_summaryLabel->setText(tr("Querying %1 computers...").arg(m_targets.size()));

	for (const auto& target : m_targets)
	{
		const auto it = m_resultRowByComputer.constFind(target.data());
		if (it != m_resultRowByComputer.constEnd())
		{
			m_resultTable->item(it.value(), 2)->setText(tr("Querying..."));
			m_resultTable->item(it.value(), 3)->setText(QString());
		}
	}

	m_plugin.requestInstalledSoftwareList(m_targets);
}



void RemoteUninstallDialog::rebuildSoftwareTable()
{
	m_aggregated.clear();

	for (const auto& target : m_targets)
	{
		const auto entries = m_softwareByComputer.value(target.data());
		for (const auto& entry : entries)
		{
			const QString key = entry.aggregationKey();
			auto& group = m_aggregated[key];
			if (group.computers.isEmpty())
			{
				group.sample = entry;
			}
			group.computers.append(target);
		}
	}

	const QString filter = m_searchEdit->text().trimmed();
	m_softwareTable->setRowCount(0);
	m_visibleKeys.clear();

	for (auto it = m_aggregated.constBegin(); it != m_aggregated.constEnd(); ++it)
	{
		const auto& group = it.value();
		if (!filter.isEmpty() &&
			!group.sample.name.contains(filter, Qt::CaseInsensitive) &&
			!group.sample.publisher.contains(filter, Qt::CaseInsensitive))
		{
			continue;
		}

		const int row = m_softwareTable->rowCount();
		m_softwareTable->insertRow(row);
		m_softwareTable->setItem(row, 0, new QTableWidgetItem(group.sample.name));
		m_softwareTable->setItem(row, 1, new QTableWidgetItem(group.sample.version));
		m_softwareTable->setItem(row, 2, new QTableWidgetItem(group.sample.publisher));
		m_softwareTable->setItem(row, 3, new QTableWidgetItem(
			group.sample.isMsi ? tr("MSI") : (!group.sample.quietUninstallString.isEmpty() ? tr("Quiet EXE") : tr("EXE"))));
		m_softwareTable->setItem(row, 4, new QTableWidgetItem(
			tr("%1 / %2").arg(group.computers.size()).arg(m_targets.size())));

		m_visibleKeys.append(it.key());
	}
}



void RemoteUninstallDialog::onUninstallClicked()
{
	const int row = m_softwareTable->currentRow();
	if (row < 0 || row >= m_visibleKeys.size())
	{
		QMessageBox::information(this, windowTitle(), tr("Please select a software package to uninstall."));
		return;
	}

	const auto& group = m_aggregated[m_visibleKeys[row]];

	const auto reply = QMessageBox::question(
		this,
		tr("Confirm Remote Uninstallation"),
		tr("Do you really want to uninstall <b>%1</b> (%2) from <b>%3</b> computer(s)?")
			.arg(group.sample.name.toHtmlEscaped(),
				 group.sample.version.toHtmlEscaped())
			.arg(group.computers.size()));

	if (reply != QMessageBox::Yes)
	{
		return;
	}

	const QString jobId = QUuid::createUuid().toString(QUuid::WithoutBraces);
	const QString extraSilentArgs = m_extraSilentArgsEdit->text().trimmed();

	for (const auto& target : group.computers)
	{
		const auto it = m_resultRowByComputer.constFind(target.data());
		if (it != m_resultRowByComputer.constEnd())
		{
			m_resultTable->item(it.value(), 2)->setText(tr("Uninstalling..."));
			m_resultTable->item(it.value(), 3)->setText(QString());
		}
	}

	m_plugin.startRemoteUninstall(jobId, group.sample, extraSilentArgs, group.computers);
}
