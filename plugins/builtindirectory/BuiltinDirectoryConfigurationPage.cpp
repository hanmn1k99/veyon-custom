// SPDX-FileCopyrightText: 2017-2026 Tobias Junghans <tobydox@veyon.io>
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QFile>
#include <QFileDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QPushButton>
#include <QTextStream>

#include "BuiltinDirectoryConfiguration.h"
#include "BuiltinDirectoryConfigurationPage.h"
#include "Configuration/UiMapping.h"
#include "NetworkObjectModel.h"
#include "ObjectManager.h"

#include "ui_BuiltinDirectoryConfigurationPage.h"

BuiltinDirectoryConfigurationPage::BuiltinDirectoryConfigurationPage(BuiltinDirectoryConfiguration& configuration, QWidget* parent) :
	ConfigurationPage(parent),
	ui(new Ui::BuiltinDirectoryConfigurationPage),
	m_configuration(configuration)
{
	ui->setupUi(this);

	auto* importButton = new QPushButton(QIcon(QStringLiteral(":/core/document-open.png")),
										 tr("Import CSV/JSON..."), this);
	auto* exportButton = new QPushButton(QIcon(QStringLiteral(":/core/document-save.png")),
										 tr("Export CSV/JSON..."), this);
	ui->horizontalLayout->addWidget(importButton);
	ui->horizontalLayout->addWidget(exportButton);

	connect(importButton, &QPushButton::clicked, this, &BuiltinDirectoryConfigurationPage::importDirectory);
	connect(exportButton, &QPushButton::clicked, this, &BuiltinDirectoryConfigurationPage::exportDirectory);

	ui->label_3->setText(tr("You can import or export the locations and computers list directly using CSV (Location,Name,HostAddress,MacAddress) or JSON files."));

	populateLocations();

	connect(ui->locationTableWidget, &QTableWidget::currentItemChanged,
			this, &BuiltinDirectoryConfigurationPage::populateComputers);
}



BuiltinDirectoryConfigurationPage::~BuiltinDirectoryConfigurationPage()
{
	delete ui;
}



void BuiltinDirectoryConfigurationPage::resetWidgets()
{
	populateLocations();

	ui->locationTableWidget->setCurrentCell(0, 0);
}



void BuiltinDirectoryConfigurationPage::connectWidgetsToProperties()
{
}



void BuiltinDirectoryConfigurationPage::applyConfiguration()
{
}



void BuiltinDirectoryConfigurationPage::addLocation()
{
	ObjectManager<NetworkObject> objectManager(m_configuration.networkObjects());
	objectManager.add(NetworkObject(NetworkObject::Type::Location,
									objectManager.generateUniqueName(tr("New location")),
									{}, {}, {}, QUuid::createUuid()));
	m_configuration.setNetworkObjects(objectManager.objects());

	populateLocations();

	ui->locationTableWidget->setCurrentCell(ui->locationTableWidget->rowCount() - 1, 0);
}



void BuiltinDirectoryConfigurationPage::updateLocation()
{
	auto currentLocationIndex = ui->locationTableWidget->currentIndex();
	if (currentLocationIndex.isValid() == false)
	{
		return;
	}

	ObjectManager<NetworkObject> objectManager(m_configuration.networkObjects());
	objectManager.update(currentLocationObject());
	m_configuration.setNetworkObjects(objectManager.objects());

	populateLocations();

	ui->locationTableWidget->setCurrentIndex(currentLocationIndex);
}



void BuiltinDirectoryConfigurationPage::removeLocation()
{
	auto currentRow = ui->locationTableWidget->currentRow();

	ObjectManager<NetworkObject> objectManager(m_configuration.networkObjects());
	objectManager.remove(currentLocationObject().uid(), true);
	m_configuration.setNetworkObjects(objectManager.objects());

	populateLocations();

	if (currentRow > 0)
	{
		ui->locationTableWidget->setCurrentCell(currentRow - 1, 0);
	}
	else if (ui->locationTableWidget->rowCount() > 0)
	{
		ui->locationTableWidget->setCurrentCell(currentRow, 0);
	}
}



void BuiltinDirectoryConfigurationPage::moveLocationUp()
{
	const int row = ui->locationTableWidget->currentRow();

	if (row <= 0)
	{
		return;
	}

	ObjectManager<NetworkObject> objectManager(m_configuration.networkObjects());
	objectManager.moveUp(currentLocationObject().uid());
	m_configuration.setNetworkObjects(objectManager.objects());

	populateLocations();
	ui->locationTableWidget->setCurrentCell(row - 1, 0);
}



void BuiltinDirectoryConfigurationPage::moveLocationDown()
{
	const int row = ui->locationTableWidget->currentRow();

	if (row < 0 || row >= ui->locationTableWidget->rowCount() - 1)
	{
		return;
	}

	ObjectManager<NetworkObject> objectManager(m_configuration.networkObjects());
	objectManager.moveDown(currentLocationObject().uid());
	m_configuration.setNetworkObjects(objectManager.objects());

	populateLocations();
	ui->locationTableWidget->setCurrentCell(row + 1, 0);
}



void BuiltinDirectoryConfigurationPage::addComputer()
{
	auto currentLocationUid = currentLocationObject().uid();
	if (currentLocationUid.isNull())
	{
		return;
	}

	ObjectManager<NetworkObject> objectManager(m_configuration.networkObjects());
	objectManager.add(NetworkObject(NetworkObject::Type::Host,
									objectManager.generateUniqueName(tr("New computer")),
									{}, {}, {},
									QUuid::createUuid(),
									currentLocationUid));
	m_configuration.setNetworkObjects(objectManager.objects());

	populateComputers();

	ui->computerTableWidget->setCurrentCell(ui->computerTableWidget->rowCount() - 1, 0);
}



void BuiltinDirectoryConfigurationPage::updateComputer()
{
	auto currentComputerIndex = ui->computerTableWidget->currentIndex();
	if (currentComputerIndex.isValid() == false)
	{
		return;
	}

	ObjectManager<NetworkObject> objectManager(m_configuration.networkObjects());
	objectManager.update(currentComputerObject());
	m_configuration.setNetworkObjects(objectManager.objects());

	populateComputers();

	ui->computerTableWidget->setCurrentIndex(currentComputerIndex);
}



void BuiltinDirectoryConfigurationPage::removeComputer()
{
	ObjectManager<NetworkObject> objectManager(m_configuration.networkObjects());
	objectManager.remove(currentComputerObject().uid());
	m_configuration.setNetworkObjects(objectManager.objects());

	populateComputers();
}



void BuiltinDirectoryConfigurationPage::moveComputerUp()
{
	const int row = ui->computerTableWidget->currentRow();

	if (row <= 0)
	{
		return;
	}

	ObjectManager<NetworkObject> objectManager(m_configuration.networkObjects());
	objectManager.moveUp(currentComputerObject().uid());
	m_configuration.setNetworkObjects(objectManager.objects());

	populateComputers();
	ui->computerTableWidget->setCurrentCell(row - 1, 0);
}



void BuiltinDirectoryConfigurationPage::moveComputerDown()
{
	const int row = ui->computerTableWidget->currentRow();

	if (row < 0 || row >= ui->computerTableWidget->rowCount() - 1)
	{
		return;
	}

	ObjectManager<NetworkObject> objectManager(m_configuration.networkObjects());
	objectManager.moveDown(currentComputerObject().uid());
	m_configuration.setNetworkObjects(objectManager.objects());

	populateComputers();
	ui->computerTableWidget->setCurrentCell(row + 1, 0);
}



void BuiltinDirectoryConfigurationPage::importDirectory()
{
	const QString fileName = QFileDialog::getOpenFileName(
		this,
		tr("Import Locations and Computers"),
		{},
		tr("CSV or JSON files (*.csv *.json);;CSV files (*.csv);;JSON files (*.json)"));

	if (fileName.isEmpty())
	{
		return;
	}

	QFile file(fileName);
	if (!file.open(QFile::ReadOnly))
	{
		QMessageBox::critical(this, tr("Import failed"),
							  tr("Could not open file \"%1\".").arg(fileName));
		return;
	}

	const QByteArray rawData = file.readAll();
	file.close();

	if (fileName.endsWith(QStringLiteral(".json"), Qt::CaseInsensitive))
	{
		const auto doc = QJsonDocument::fromJson(rawData);
		QJsonArray importedObjects;
		if (doc.isArray())
		{
			importedObjects = doc.array();
		}
		else if (doc.isObject() && doc.object().contains(QStringLiteral("networkObjects")))
		{
			importedObjects = doc.object()[QStringLiteral("networkObjects")].toArray();
		}
		else
		{
			QMessageBox::warning(this, tr("Import failed"),
								 tr("Invalid JSON format for locations and computers."));
			return;
		}

		m_configuration.setNetworkObjects(importedObjects);
		populateLocations();
		if (ui->locationTableWidget->rowCount() > 0)
		{
			ui->locationTableWidget->setCurrentCell(0, 0);
		}
		populateComputers();

		QMessageBox::information(this, tr("Import completed"),
								 tr("Successfully imported %1 entries from JSON.").arg(importedObjects.size()));
		return;
	}

	// CSV format: Location,Name,HostAddress,MacAddress (supports comma or semicolon)
	QString text = QString::fromUtf8(rawData);
	if (text.startsWith(QChar(0xFEFF)))
	{
		text.remove(0, 1);
	}

	ObjectManager<NetworkObject> objectManager(m_configuration.networkObjects());
	QHash<QString, NetworkObject::Uid> locationByName;

	for (const auto& existingVal : m_configuration.networkObjects())
	{
		const NetworkObject obj(existingVal.toObject());
		if (obj.type() == NetworkObject::Type::Location)
		{
			locationByName.insert(obj.name().toLower(), obj.uid());
		}
	}

	int importedCount = 0;
	const QStringList lines = text.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
	for (int i = 0; i < lines.size(); ++i)
	{
		QString line = lines[i].trimmed();
		if (line.isEmpty() || line.startsWith(QLatin1Char('#')))
		{
			continue;
		}

		const QChar sep = (line.count(QLatin1Char(';')) > line.count(QLatin1Char(',')))
							  ? QLatin1Char(';')
							  : QLatin1Char(',');
		QStringList cols = line.split(sep);
		for (auto& c : cols)
		{
			c = c.trimmed();
			if (c.startsWith(QLatin1Char('"')) && c.endsWith(QLatin1Char('"')) && c.size() >= 2)
			{
				c = c.mid(1, c.size() - 2);
			}
		}

		if (cols.size() < 3)
		{
			continue;
		}

		// Skip header row
		if (i == 0 &&
			(cols[0].compare(QStringLiteral("Location"), Qt::CaseInsensitive) == 0 ||
			 cols[0].compare(QStringLiteral("Phòng máy"), Qt::CaseInsensitive) == 0))
		{
			continue;
		}

		const QString locName = cols[0];
		const QString compName = cols[1];
		const QString hostAddr = cols[2];
		const QString macAddr = cols.size() >= 4 ? cols[3] : QString();

		if (locName.isEmpty() || compName.isEmpty())
		{
			continue;
		}

		NetworkObject::Uid locUid = locationByName.value(locName.toLower());
		if (locUid.isNull())
		{
			locUid = QUuid::createUuid();
			objectManager.add(NetworkObject(NetworkObject::Type::Location,
											locName, {}, {}, {}, locUid));
			locationByName.insert(locName.toLower(), locUid);
		}

		objectManager.add(NetworkObject(NetworkObject::Type::Host,
										compName, hostAddr, macAddr, {},
										QUuid::createUuid(), locUid));
		++importedCount;
	}

	m_configuration.setNetworkObjects(objectManager.objects());
	populateLocations();
	if (ui->locationTableWidget->rowCount() > 0)
	{
		ui->locationTableWidget->setCurrentCell(0, 0);
	}
	populateComputers();

	QMessageBox::information(this, tr("Import completed"),
							 tr("Successfully imported %1 computer(s) from CSV.").arg(importedCount));
}



void BuiltinDirectoryConfigurationPage::exportDirectory()
{
	const QString fileName = QFileDialog::getSaveFileName(
		this,
		tr("Export Locations and Computers"),
		QStringLiteral("veyon-computers.csv"),
		tr("CSV files (*.csv);;JSON files (*.json)"));

	if (fileName.isEmpty())
	{
		return;
	}

	QFile file(fileName);
	if (!file.open(QFile::WriteOnly | QFile::Truncate))
	{
		QMessageBox::critical(this, tr("Export failed"),
							  tr("Could not write file \"%1\".").arg(fileName));
		return;
	}

	const auto networkObjects = m_configuration.networkObjects();

	if (fileName.endsWith(QStringLiteral(".json"), Qt::CaseInsensitive))
	{
		QJsonObject root;
		root[QStringLiteral("version")] = 1;
		root[QStringLiteral("networkObjects")] = networkObjects;
		file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
		file.close();

		QMessageBox::information(this, tr("Export completed"),
								 tr("Successfully exported locations and computers to JSON."));
		return;
	}

	// Export CSV with UTF-8 BOM for clean Vietnamese display in Excel
	QHash<NetworkObject::Uid, QString> locationNames;
	for (const auto& val : networkObjects)
	{
		const NetworkObject obj(val.toObject());
		if (obj.type() == NetworkObject::Type::Location)
		{
			locationNames.insert(obj.uid(), obj.name());
		}
	}

	auto csvEscape = [](QString v) -> QString {
		if (v.contains(QLatin1Char(',')) || v.contains(QLatin1Char('"')) || v.contains(QLatin1Char('\n')))
		{
			v.replace(QLatin1Char('"'), QStringLiteral("\"\""));
			return QLatin1Char('"') + v + QLatin1Char('"');
		}
		return v;
	};

	QByteArray out;
	out.append("\xEF\xBB\xBF"); // UTF-8 BOM
	out.append("Location,Name,HostAddress,MacAddress\r\n");

	int exportedCount = 0;
	for (const auto& val : networkObjects)
	{
		const NetworkObject obj(val.toObject());
		if (obj.type() == NetworkObject::Type::Host)
		{
			const QString locName = locationNames.value(obj.parentUid());
			const QString row = QStringLiteral("%1,%2,%3,%4\r\n")
									.arg(csvEscape(locName),
										 csvEscape(obj.name()),
										 csvEscape(obj.hostAddress()),
										 csvEscape(obj.macAddress()));
			out.append(row.toUtf8());
			++exportedCount;
		}
	}

	file.write(out);
	file.close();

	QMessageBox::information(this, tr("Export completed"),
							 tr("Successfully exported %1 computer(s) to CSV.").arg(exportedCount));
}



void BuiltinDirectoryConfigurationPage::populateLocations()
{
	ui->locationTableWidget->setUpdatesEnabled(false);
	ui->locationTableWidget->clear();
	ui->locationTableWidget->setRowCount(0);

	ui->addComputerButton->setEnabled(false);

	int rowCount = 0;

	const auto networkObjects = m_configuration.networkObjects();
	for (const auto& networkObjectValue : networkObjects)
	{
		const NetworkObject networkObject(networkObjectValue.toObject());
		if (networkObject.type() == NetworkObject::Type::Location)
		{
			auto item = new QTableWidgetItem(networkObject.name());
			item->setData(NetworkObjectModel::UidRole, networkObject.uid());
			ui->locationTableWidget->setRowCount(++rowCount);
			ui->locationTableWidget->setItem(rowCount - 1, 0, item);
		}
	}

	ui->locationTableWidget->setUpdatesEnabled(true);

	if (rowCount > 0)
		ui->addComputerButton->setEnabled(true);
}



void BuiltinDirectoryConfigurationPage::populateComputers()
{
	auto parentUid = currentLocationObject().uid();

	ui->computerTableWidget->setUpdatesEnabled(false);
	ui->computerTableWidget->setRowCount(0);

	int rowCount = 0;

	const auto networkObjects = m_configuration.networkObjects();
	for (const auto& networkObjectValue : networkObjects)
	{
		const NetworkObject networkObject(networkObjectValue.toObject());

		if (networkObject.type() == NetworkObject::Type::Host &&
			networkObject.parentUid() == parentUid)
		{
			auto nameItem = new QTableWidgetItem(networkObject.name());
			nameItem->setData(NetworkObjectModel::UidRole, networkObject.uid());
			nameItem->setData(NetworkObjectModel::ParentUidRole, networkObject.parentUid());

			ui->computerTableWidget->setRowCount(rowCount + 1);
			ui->computerTableWidget->setItem(rowCount, 0, nameItem);
			ui->computerTableWidget->setItem(rowCount, 1, new QTableWidgetItem(networkObject.hostAddress()));
			ui->computerTableWidget->setItem(rowCount, 2, new QTableWidgetItem(networkObject.macAddress()));
			++rowCount;
		}
	}

	ui->computerTableWidget->setUpdatesEnabled(true);

	ui->addComputerButton->setEnabled(currentLocationObject().uid().isNull() == false);
}



NetworkObject BuiltinDirectoryConfigurationPage::currentLocationObject() const
{
	const auto selectedLocation = ui->locationTableWidget->currentItem();
	if (selectedLocation)
	{
		return NetworkObject(NetworkObject::Type::Location,
							 selectedLocation->text(),
							 {},
							 {},
							 {},
							 selectedLocation->data(NetworkObjectModel::UidRole).toUuid(),
							 selectedLocation->data(NetworkObjectModel::ParentUidRole).toUuid());
	}

	return NetworkObject();
}



NetworkObject BuiltinDirectoryConfigurationPage::currentComputerObject() const
{
	const int row = ui->computerTableWidget->currentRow();
	if (row >= 0)
	{
		auto nameItem = ui->computerTableWidget->item(row, 0);
		auto hostAddressItem = ui->computerTableWidget->item(row, 1);
		auto macAddressItem = ui->computerTableWidget->item(row, 2);

		return NetworkObject(NetworkObject::Type::Host,
							 nameItem->text(),
							 hostAddressItem->text().trimmed(),
							 macAddressItem->text().trimmed(),
							 {},
							 nameItem->data(NetworkObjectModel::UidRole).toUuid(),
							 nameItem->data(NetworkObjectModel::ParentUidRole).toUuid());
	}

	return NetworkObject();
}
