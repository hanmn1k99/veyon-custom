// SPDX-FileCopyrightText: 2026 Veyon Custom Contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRadioButton>
#include <QTableWidget>
#include <QUuid>
#include <QVBoxLayout>

#include "Computer.h"
#include "RemoteInstallDialog.h"
#include "SoftwareManagementPlugin.h"


RemoteInstallDialog::RemoteInstallDialog(SoftwareManagementPlugin& plugin,
										 const ComputerControlInterfaceList& targets,
										 QWidget* parent) :
	QDialog(parent),
	m_plugin(plugin),
	m_targets(targets)
{
	setWindowTitle(tr("Remote Software Installation (%1 computers)").arg(targets.size()));
	resize(760, 520);

	auto* mainLayout = new QVBoxLayout(this);

	// Source group
	auto* sourceGroup = new QGroupBox(tr("Package Source"), this);
	auto* sourceLayout = new QVBoxLayout(sourceGroup);

	auto* modeRow = new QHBoxLayout();
	m_localFileRadio = new QRadioButton(tr("Local installer (.msi / .exe)"), sourceGroup);
	m_uncShareRadio = new QRadioButton(tr("Network share path (\\\\Server\\Share\\...)"), sourceGroup);
	m_wingetRadio = new QRadioButton(tr("Winget Package ID"), sourceGroup);
	m_localFileRadio->setChecked(true);

	modeRow->addWidget(m_localFileRadio);
	modeRow->addWidget(m_uncShareRadio);
	modeRow->addWidget(m_wingetRadio);
	sourceLayout->addLayout(modeRow);

	auto* pathRow = new QHBoxLayout();
	m_sourceEdit = new QLineEdit(sourceGroup);
	m_browseButton = new QPushButton(tr("Browse..."), sourceGroup);
	pathRow->addWidget(m_sourceEdit, 1);
	pathRow->addWidget(m_browseButton);
	sourceLayout->addLayout(pathRow);

	auto* argsForm = new QFormLayout();
	m_silentPresetCombo = new QComboBox(sourceGroup);
	m_silentPresetCombo->addItem(tr("Auto / MSI Standard (/qn /norestart)"), QStringLiteral("/qn /norestart"));
	m_silentPresetCombo->addItem(tr("Inno Setup (/VERYSILENT /NORESTART)"), QStringLiteral("/VERYSILENT /NORESTART"));
	m_silentPresetCombo->addItem(tr("NSIS (/S)"), QStringLiteral("/S"));
	m_silentPresetCombo->addItem(tr("WiX / Burn (/quiet /norestart)"), QStringLiteral("/quiet /norestart"));
	m_silentPresetCombo->addItem(tr("Custom arguments"), QString());

	m_silentArgsEdit = new QLineEdit(QStringLiteral("/qn /norestart"), sourceGroup);

	argsForm->addRow(tr("Silent install preset:"), m_silentPresetCombo);
	argsForm->addRow(tr("Arguments:"), m_silentArgsEdit);
	sourceLayout->addLayout(argsForm);

	mainLayout->addWidget(sourceGroup);

	// Status table
	m_statusTable = new QTableWidget(0, 4, this);
	m_statusTable->setHorizontalHeaderLabels({tr("Computer"), tr("Address"), tr("Status"), tr("Details")});
	m_statusTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
	m_statusTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
	m_statusTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
	m_statusTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Stretch);
	m_statusTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
	m_statusTable->setSelectionBehavior(QAbstractItemView::SelectRows);

	for (const auto& target : m_targets)
	{
		const int row = m_statusTable->rowCount();
		m_statusTable->insertRow(row);
		m_statusTable->setItem(row, 0, new QTableWidgetItem(target->computer().displayName()));
		m_statusTable->setItem(row, 1, new QTableWidgetItem(target->computer().hostName()));
		m_statusTable->setItem(row, 2, new QTableWidgetItem(tr("Ready")));
		m_statusTable->setItem(row, 3, new QTableWidgetItem());
		m_rowByComputer.insert(target.data(), row);
	}

	mainLayout->addWidget(m_statusTable, 1);

	// Action buttons
	auto* bottomRow = new QHBoxLayout();
	m_installButton = new QPushButton(tr("Start Installation"), this);
	auto* closeButton = new QPushButton(tr("Close"), this);

	bottomRow->addStretch();
	bottomRow->addWidget(m_installButton);
	bottomRow->addWidget(closeButton);
	mainLayout->addLayout(bottomRow);

	connect(m_localFileRadio, &QRadioButton::toggled, this, &RemoteInstallDialog::onSourceModeChanged);
	connect(m_uncShareRadio, &QRadioButton::toggled, this, &RemoteInstallDialog::onSourceModeChanged);
	connect(m_wingetRadio, &QRadioButton::toggled, this, &RemoteInstallDialog::onSourceModeChanged);
	connect(m_browseButton, &QPushButton::clicked, this, &RemoteInstallDialog::onBrowseFile);
	connect(m_silentPresetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
			this, &RemoteInstallDialog::onPresetChanged);
	connect(m_installButton, &QPushButton::clicked, this, &RemoteInstallDialog::onStartInstall);
	connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);

	onSourceModeChanged();
}



void RemoteInstallDialog::updateComputerStatus(const ComputerControlInterface::Pointer& computer,
											   const QString& status,
											   const QString& details)
{
	const auto it = m_rowByComputer.constFind(computer.data());
	if (it == m_rowByComputer.constEnd())
	{
		return;
	}

	const int row = it.value();
	m_statusTable->item(row, 2)->setText(status);
	if (!details.isEmpty())
	{
		m_statusTable->item(row, 3)->setText(details);
	}
}



void RemoteInstallDialog::onSourceModeChanged()
{
	if (m_localFileRadio->isChecked())
	{
		m_browseButton->setEnabled(true);
		m_sourceEdit->setPlaceholderText(tr("Select local .msi or .exe installer file..."));
	}
	else if (m_uncShareRadio->isChecked())
	{
		m_browseButton->setEnabled(false);
		m_sourceEdit->setPlaceholderText(tr("\\\\Server\\Share\\Installers\\app.msi"));
	}
	else
	{
		m_browseButton->setEnabled(false);
		m_sourceEdit->setPlaceholderText(tr("e.g. Google.Chrome or 7zip.7zip"));
		m_silentArgsEdit->clear();
	}
}



void RemoteInstallDialog::onBrowseFile()
{
	const auto filePath = QFileDialog::getOpenFileName(this, tr("Select Installer Package"), {},
													   tr("Installers (*.msi *.exe);;All files (*)"));
	if (filePath.isEmpty())
	{
		return;
	}

	m_sourceEdit->setText(filePath);
	if (QFileInfo(filePath).suffix().compare(QStringLiteral("msi"), Qt::CaseInsensitive) == 0)
	{
		m_silentPresetCombo->setCurrentIndex(0);
		m_silentArgsEdit->setText(QStringLiteral("/qn /norestart"));
	}
}



void RemoteInstallDialog::onPresetChanged(int index)
{
	const auto preset = m_silentPresetCombo->itemData(index).toString();
	if (!preset.isEmpty())
	{
		m_silentArgsEdit->setText(preset);
	}
}



void RemoteInstallDialog::onStartInstall()
{
	const QString source = m_sourceEdit->text().trimmed();
	if (source.isEmpty())
	{
		QMessageBox::warning(this, windowTitle(), tr("Please specify a package source."));
		return;
	}

	if (m_localFileRadio->isChecked() && !QFileInfo::exists(source))
	{
		QMessageBox::warning(this, windowTitle(), tr("The selected installer file does not exist."));
		return;
	}

	const QString jobId = QUuid::createUuid().toString(QUuid::WithoutBraces);
	const QString silentArgs = m_silentArgsEdit->text().trimmed();

	for (const auto& target : m_targets)
	{
		updateComputerStatus(target,
							 m_localFileRadio->isChecked() ? tr("Uploading...") : tr("Installing..."),
							 QString());
	}

	if (m_localFileRadio->isChecked())
	{
		m_plugin.startRemoteInstallFromFile(jobId, source, silentArgs, m_targets);
	}
	else
	{
		m_plugin.startRemoteInstallFromSource(jobId, source, silentArgs,
											  m_wingetRadio->isChecked(), m_targets);
	}
}
