// SPDX-FileCopyrightText: 2026 Veyon Custom Contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTabWidget>
#include <QVBoxLayout>

#include "DesktopServiceObject.h"
#include "QuickLaunchManagerDialog.h"


namespace
{

bool promptServiceItem(QWidget* parent, const QString& title, bool isWebsite,
					   QString& name, QString& path)
{
	QDialog dlg(parent);
	dlg.setWindowTitle(title);
	dlg.resize(460, 140);

	auto* layout = new QVBoxLayout(&dlg);
	auto* form = new QFormLayout();

	auto* nameEdit = new QLineEdit(name, &dlg);
	auto* pathEdit = new QLineEdit(path, &dlg);
	pathEdit->setPlaceholderText(isWebsite
									 ? QuickLaunchManagerDialog::tr("https://example.com")
									 : QuickLaunchManagerDialog::tr("C:\\Program Files\\...\\app.exe"));

	form->addRow(QuickLaunchManagerDialog::tr("Name:"), nameEdit);
	form->addRow(isWebsite ? QuickLaunchManagerDialog::tr("Website URL:")
						   : QuickLaunchManagerDialog::tr("Application path / command:"),
				 pathEdit);

	layout->addLayout(form);

	auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dlg);
	QObject::connect(buttons, &QDialogButtonBox::accepted, &dlg, [&]() {
		if (nameEdit->text().trimmed().isEmpty() || pathEdit->text().trimmed().isEmpty())
		{
			QMessageBox::warning(&dlg, title,
								 QuickLaunchManagerDialog::tr("Please enter both a name and a path/URL."));
			return;
		}
		dlg.accept();
	});
	QObject::connect(buttons, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
	layout->addWidget(buttons);

	if (dlg.exec() == QDialog::Accepted)
	{
		name = nameEdit->text().trimmed();
		path = pathEdit->text().trimmed();
		return true;
	}

	return false;
}

} // namespace


QuickLaunchManagerDialog::QuickLaunchManagerDialog(const QJsonArray& applications,
												   const QJsonArray& websites,
												   QWidget* parent) :
	QDialog(parent)
{
	setWindowTitle(tr("Manage Quick Launch Menu"));
	resize(680, 440);

	auto* mainLayout = new QVBoxLayout(this);

	m_tabWidget = new QTabWidget(this);
	m_tabWidget->addTab(createTab(m_appsTable, tr("Application Path / Command"), false),
						QIcon(QStringLiteral(":/desktopservices/preferences-desktop-launch-feedback.png")),
						tr("Applications"));
	m_tabWidget->addTab(createTab(m_websitesTable, tr("Website URL"), true),
						QIcon(QStringLiteral(":/desktopservices/internet-web-browser.png")),
						tr("Websites"));

	populateTable(m_appsTable, applications);
	populateTable(m_websitesTable, websites);

	mainLayout->addWidget(m_tabWidget);

	auto* bottomRow = new QHBoxLayout();
	auto* importBtn = new QPushButton(tr("Import JSON..."), this);
	auto* exportBtn = new QPushButton(tr("Export JSON..."), this);
	connect(importBtn, &QPushButton::clicked, this, &QuickLaunchManagerDialog::importFromJson);
	connect(exportBtn, &QPushButton::clicked, this, &QuickLaunchManagerDialog::exportToJson);
	bottomRow->addWidget(importBtn);
	bottomRow->addWidget(exportBtn);
	bottomRow->addStretch();

	auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
	connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
	bottomRow->addWidget(buttonBox);

	mainLayout->addLayout(bottomRow);
}



QJsonArray QuickLaunchManagerDialog::applications() const
{
	return extractTable(m_appsTable, false);
}



QJsonArray QuickLaunchManagerDialog::websites() const
{
	return extractTable(m_websitesTable, true);
}



QWidget* QuickLaunchManagerDialog::createTab(QTableWidget*& table, const QString& pathHeader, bool isWebsite)
{
	auto* container = new QWidget(this);
	auto* layout = new QHBoxLayout(container);

	table = new QTableWidget(0, 2, container);
	table->setHorizontalHeaderLabels({tr("Name"), pathHeader});
	table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
	table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
	table->setSelectionBehavior(QAbstractItemView::SelectRows);
	table->setSelectionMode(QAbstractItemView::SingleSelection);
	table->setEditTriggers(QAbstractItemView::NoEditTriggers);

	connect(table, &QTableWidget::cellDoubleClicked, this, [this, table, isWebsite](int, int) {
		editItem(table, isWebsite);
	});

	auto* btnLayout = new QVBoxLayout();
	auto* addBtn = new QPushButton(tr("Add..."), container);
	auto* editBtn = new QPushButton(tr("Edit..."), container);
	auto* removeBtn = new QPushButton(tr("Remove"), container);
	auto* upBtn = new QPushButton(tr("Move Up"), container);
	auto* downBtn = new QPushButton(tr("Move Down"), container);

	connect(addBtn, &QPushButton::clicked, this, [this, table, isWebsite]() { addItem(table, isWebsite); });
	connect(editBtn, &QPushButton::clicked, this, [this, table, isWebsite]() { editItem(table, isWebsite); });
	connect(removeBtn, &QPushButton::clicked, this, [this, table]() { removeSelectedItem(table); });
	connect(upBtn, &QPushButton::clicked, this, [this, table]() { moveSelectedItem(table, -1); });
	connect(downBtn, &QPushButton::clicked, this, [this, table]() { moveSelectedItem(table, 1); });

	btnLayout->addWidget(addBtn);
	btnLayout->addWidget(editBtn);
	btnLayout->addWidget(removeBtn);
	btnLayout->addSpacing(12);
	btnLayout->addWidget(upBtn);
	btnLayout->addWidget(downBtn);
	btnLayout->addStretch();

	layout->addWidget(table, 1);
	layout->addLayout(btnLayout);

	return container;
}



void QuickLaunchManagerDialog::populateTable(QTableWidget* table, const QJsonArray& items)
{
	table->setRowCount(0);

	for (const auto& entry : items)
	{
		const DesktopServiceObject obj(entry.toObject());
		const int row = table->rowCount();
		table->insertRow(row);

		auto* nameItem = new QTableWidgetItem(obj.name());
		nameItem->setData(Qt::UserRole, obj.uid().toString());
		auto* pathItem = new QTableWidgetItem(obj.path());

		table->setItem(row, 0, nameItem);
		table->setItem(row, 1, pathItem);
	}
}



QJsonArray QuickLaunchManagerDialog::extractTable(QTableWidget* table, bool isWebsite) const
{
	QJsonArray result;

	const auto type = isWebsite ? DesktopServiceObject::Type::Website
								: DesktopServiceObject::Type::Application;

	for (int row = 0; row < table->rowCount(); ++row)
	{
		const auto* nameItem = table->item(row, 0);
		const auto* pathItem = table->item(row, 1);
		if (!nameItem || !pathItem)
		{
			continue;
		}

		const auto uid = DesktopServiceObject::Uid(nameItem->data(Qt::UserRole).toString());
		const DesktopServiceObject obj(type, nameItem->text(), pathItem->text(),
									   uid.isNull() ? DesktopServiceObject::Uid::createUuid() : uid);
		result.append(obj.toJson());
	}

	return result;
}



void QuickLaunchManagerDialog::addItem(QTableWidget* table, bool isWebsite)
{
	QString name;
	QString path;
	if (promptServiceItem(this,
						  isWebsite ? tr("Add Website") : tr("Add Application"),
						  isWebsite, name, path))
	{
		const int row = table->rowCount();
		table->insertRow(row);

		auto* nameItem = new QTableWidgetItem(name);
		nameItem->setData(Qt::UserRole, DesktopServiceObject::Uid::createUuid().toString());
		table->setItem(row, 0, nameItem);
		table->setItem(row, 1, new QTableWidgetItem(path));
		table->selectRow(row);
	}
}



void QuickLaunchManagerDialog::editItem(QTableWidget* table, bool isWebsite)
{
	const int row = table->currentRow();
	if (row < 0)
	{
		return;
	}

	QString name = table->item(row, 0)->text();
	QString path = table->item(row, 1)->text();

	if (promptServiceItem(this,
						  isWebsite ? tr("Edit Website") : tr("Edit Application"),
						  isWebsite, name, path))
	{
		table->item(row, 0)->setText(name);
		table->item(row, 1)->setText(path);
	}
}



void QuickLaunchManagerDialog::removeSelectedItem(QTableWidget* table)
{
	const int row = table->currentRow();
	if (row >= 0)
	{
		table->removeRow(row);
	}
}



void QuickLaunchManagerDialog::moveSelectedItem(QTableWidget* table, int delta)
{
	const int row = table->currentRow();
	const int targetRow = row + delta;
	if (row < 0 || targetRow < 0 || targetRow >= table->rowCount())
	{
		return;
	}

	for (int col = 0; col < table->columnCount(); ++col)
	{
		auto* currentItem = table->takeItem(row, col);
		auto* swapItem = table->takeItem(targetRow, col);
		table->setItem(targetRow, col, currentItem);
		table->setItem(row, col, swapItem);
	}

	table->selectRow(targetRow);
}



void QuickLaunchManagerDialog::exportToJson()
{
	const auto fileName = QFileDialog::getSaveFileName(this, tr("Export Quick Launch List"),
													   QStringLiteral("quicklaunch.json"),
													   tr("JSON files (*.json)"));
	if (fileName.isEmpty())
	{
		return;
	}

	QJsonObject root;
	root[QStringLiteral("version")] = 1;
	root[QStringLiteral("applications")] = applications();
	root[QStringLiteral("websites")] = websites();

	QFile file(fileName);
	if (file.open(QFile::WriteOnly | QFile::Truncate))
	{
		file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
	}
	else
	{
		QMessageBox::critical(this, tr("Export failed"),
							  tr("Could not write file \"%1\".").arg(fileName));
	}
}



void QuickLaunchManagerDialog::importFromJson()
{
	const auto fileName = QFileDialog::getOpenFileName(this, tr("Import Quick Launch List"),
													   {}, tr("JSON files (*.json)"));
	if (fileName.isEmpty())
	{
		return;
	}

	QFile file(fileName);
	if (!file.open(QFile::ReadOnly))
	{
		QMessageBox::critical(this, tr("Import failed"),
							  tr("Could not read file \"%1\".").arg(fileName));
		return;
	}

	const auto doc = QJsonDocument::fromJson(file.readAll());
	if (!doc.isObject())
	{
		QMessageBox::warning(this, tr("Import failed"), tr("Invalid JSON format."));
		return;
	}

	const auto root = doc.object();
	if (root.contains(QStringLiteral("applications")))
	{
		populateTable(m_appsTable, root[QStringLiteral("applications")].toArray());
	}
	if (root.contains(QStringLiteral("websites")))
	{
		populateTable(m_websitesTable, root[QStringLiteral("websites")].toArray());
	}
}
