// SPDX-FileCopyrightText: 2026 Veyon Custom Contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QDir>
#include <QFile>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QStandardPaths>
#include <QVBoxLayout>

#include "HostsFileController.h"
#include "WebsiteFilterDialog.h"


WebsiteFilterDialog::WebsiteFilterDialog(int targetCount, QWidget* parent) :
	QDialog(parent)
{
	setWindowTitle(tr("Block Specific Websites (%1 computers)").arg(targetCount));
	resize(540, 440);

	auto* mainLayout = new QVBoxLayout(this);

	auto* infoLabel = new QLabel(
		tr("Check the websites you want to block on the selected student computers. "
		   "This list is saved automatically on this computer without opening Veyon Configurator."),
		this);
	infoLabel->setWordWrap(true);
	mainLayout->addWidget(infoLabel);

	auto* addRow = new QHBoxLayout();
	m_domainEdit = new QLineEdit(this);
	m_domainEdit->setPlaceholderText(tr("Enter domain (e.g. facebook.com, youtube.com, tiktok.com)..."));
	auto* addBtn = new QPushButton(tr("Add"), this);
	addRow->addWidget(m_domainEdit, 1);
	addRow->addWidget(addBtn);
	mainLayout->addLayout(addRow);

	m_listWidget = new QListWidget(this);
	mainLayout->addWidget(m_listWidget, 1);

	auto* toolRow = new QHBoxLayout();
	auto* selectAllBtn = new QPushButton(tr("Select All"), this);
	auto* unselectAllBtn = new QPushButton(tr("Unselect All"), this);
	auto* removeBtn = new QPushButton(tr("Remove Selected"), this);
	toolRow->addWidget(selectAllBtn);
	toolRow->addWidget(unselectAllBtn);
	toolRow->addWidget(removeBtn);
	toolRow->addStretch();
	mainLayout->addLayout(toolRow);

	auto* actionRow = new QHBoxLayout();
	auto* applyBtn = new QPushButton(tr("Block Checked Websites"), this);
	auto* clearBtn = new QPushButton(tr("Unblock All Websites"), this);
	auto* cancelBtn = new QPushButton(tr("Close"), this);
	actionRow->addWidget(applyBtn);
	actionRow->addWidget(clearBtn);
	actionRow->addStretch();
	actionRow->addWidget(cancelBtn);
	mainLayout->addLayout(actionRow);

	connect(addBtn, &QPushButton::clicked, this, &WebsiteFilterDialog::onAddClicked);
	connect(m_domainEdit, &QLineEdit::returnPressed, this, &WebsiteFilterDialog::onAddClicked);
	connect(removeBtn, &QPushButton::clicked, this, &WebsiteFilterDialog::onRemoveClicked);
	connect(selectAllBtn, &QPushButton::clicked, this, [this]() { setAllChecked(true); });
	connect(unselectAllBtn, &QPushButton::clicked, this, [this]() { setAllChecked(false); });

	connect(applyBtn, &QPushButton::clicked, this, [this]() {
		saveDomains();
		m_action = Action::ApplyBlock;
		accept();
	});
	connect(clearBtn, &QPushButton::clicked, this, [this]() {
		saveDomains();
		m_action = Action::ClearBlock;
		accept();
	});
	connect(cancelBtn, &QPushButton::clicked, this, [this]() {
		saveDomains();
		reject();
	});

	loadSavedDomains();
}



QStringList WebsiteFilterDialog::checkedDomains() const
{
	QStringList result;
	for (int i = 0; i < m_listWidget->count(); ++i)
	{
		const auto* item = m_listWidget->item(i);
		if (item && item->checkState() == Qt::Checked)
		{
			result.append(item->text());
		}
	}
	return result;
}



QString WebsiteFilterDialog::storageFilePath()
{
	const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
	QDir().mkpath(dir);
	return dir + QStringLiteral("/blocked_websites.json");
}



void WebsiteFilterDialog::loadSavedDomains()
{
	QFile file(storageFilePath());
	if (!file.exists())
	{
		// Default starter presets
		addDomainEntry(QStringLiteral("facebook.com"), true);
		addDomainEntry(QStringLiteral("youtube.com"), true);
		addDomainEntry(QStringLiteral("tiktok.com"), true);
		addDomainEntry(QStringLiteral("instagram.com"), false);
		addDomainEntry(QStringLiteral("gamevui.vn"), false);
		return;
	}

	if (!file.open(QFile::ReadOnly))
	{
		return;
	}

	const auto doc = QJsonDocument::fromJson(file.readAll());
	const auto items = doc.object()[QStringLiteral("domains")].toArray();
	for (const auto& entry : items)
	{
		const auto obj = entry.toObject();
		const QString domain = obj[QStringLiteral("domain")].toString();
		const bool checked = obj[QStringLiteral("checked")].toBool(true);
		if (!domain.isEmpty())
		{
			addDomainEntry(domain, checked);
		}
	}
}



void WebsiteFilterDialog::saveDomains() const
{
	QJsonArray arr;
	for (int i = 0; i < m_listWidget->count(); ++i)
	{
		const auto* item = m_listWidget->item(i);
		if (!item)
		{
			continue;
		}
		QJsonObject obj;
		obj[QStringLiteral("domain")] = item->text();
		obj[QStringLiteral("checked")] = (item->checkState() == Qt::Checked);
		arr.append(obj);
	}

	QJsonObject root;
	root[QStringLiteral("version")] = 1;
	root[QStringLiteral("domains")] = arr;

	QFile file(storageFilePath());
	if (file.open(QFile::WriteOnly | QFile::Truncate))
	{
		file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
	}
}



void WebsiteFilterDialog::addDomainEntry(const QString& domain, bool checked)
{
	for (int i = 0; i < m_listWidget->count(); ++i)
	{
		if (m_listWidget->item(i)->text().compare(domain, Qt::CaseInsensitive) == 0)
		{
			m_listWidget->item(i)->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
			return;
		}
	}

	auto* item = new QListWidgetItem(domain, m_listWidget);
	item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
	item->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
}



void WebsiteFilterDialog::onAddClicked()
{
	const QString clean = HostsFileController::sanitizeDomain(m_domainEdit->text());
	if (clean.isEmpty())
	{
		QMessageBox::warning(this, windowTitle(),
							 tr("Invalid domain name. Example: facebook.com or youtube.com"));
		return;
	}

	addDomainEntry(clean, true);
	m_domainEdit->clear();
	saveDomains();
}



void WebsiteFilterDialog::onRemoveClicked()
{
	const int row = m_listWidget->currentRow();
	if (row >= 0)
	{
		delete m_listWidget->takeItem(row);
		saveDomains();
	}
}



void WebsiteFilterDialog::setAllChecked(bool checked)
{
	for (int i = 0; i < m_listWidget->count(); ++i)
	{
		m_listWidget->item(i)->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
	}
}
