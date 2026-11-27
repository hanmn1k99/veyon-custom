// SPDX-FileCopyrightText: 2026 Veyon Custom Contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QJsonObject>
#include <QString>

struct SoftwareEntry
{
	QString name;
	QString version;
	QString publisher;
	bool isMsi{false};
	QString productCode;
	QString quietUninstallString;
	QString uninstallString;

	QString aggregationKey() const
	{
		return name.toLower() + QLatin1Char('|') + version.toLower();
	}

	QJsonObject toJson() const
	{
		QJsonObject obj;
		obj[QStringLiteral("name")] = name;
		obj[QStringLiteral("version")] = version;
		obj[QStringLiteral("publisher")] = publisher;
		obj[QStringLiteral("isMsi")] = isMsi;
		obj[QStringLiteral("productCode")] = productCode;
		obj[QStringLiteral("quietUninstallString")] = quietUninstallString;
		obj[QStringLiteral("uninstallString")] = uninstallString;
		return obj;
	}

	static SoftwareEntry fromJson(const QJsonObject& obj)
	{
		SoftwareEntry e;
		e.name = obj[QStringLiteral("name")].toString();
		e.version = obj[QStringLiteral("version")].toString();
		e.publisher = obj[QStringLiteral("publisher")].toString();
		e.isMsi = obj[QStringLiteral("isMsi")].toBool();
		e.productCode = obj[QStringLiteral("productCode")].toString();
		e.quietUninstallString = obj[QStringLiteral("quietUninstallString")].toString();
		e.uninstallString = obj[QStringLiteral("uninstallString")].toString();
		return e;
	}
};
