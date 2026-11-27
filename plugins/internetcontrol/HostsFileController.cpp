// SPDX-FileCopyrightText: 2026 Veyon Custom Contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QFile>
#include <QProcess>
#include <QRegularExpression>
#include <QSet>
#include <QTextStream>
#include <QUrl>

#include "HostsFileController.h"
#include "VeyonCore.h"

#ifdef Q_OS_WIN
#include <windows.h>
#endif


namespace
{

const QString BeginMarker = QStringLiteral("# BEGIN VEYON_WEBSITE_BLOCK");
const QString EndMarker = QStringLiteral("# END VEYON_WEBSITE_BLOCK");

QString stripVeyonBlock(const QString& content)
{
	const QStringList lines = content.split(QLatin1Char('\n'));
	QStringList kept;
	kept.reserve(lines.size());

	bool insideBlock = false;
	for (QString line : lines)
	{
		if (line.endsWith(QLatin1Char('\r')))
		{
			line.chop(1);
		}

		if (line.trimmed() == BeginMarker)
		{
			insideBlock = true;
			continue;
		}
		if (line.trimmed() == EndMarker)
		{
			insideBlock = false;
			continue;
		}
		if (!insideBlock)
		{
			kept.append(line);
		}
	}

	while (!kept.isEmpty() && kept.last().trimmed().isEmpty())
	{
		kept.removeLast();
	}

	return kept.join(QStringLiteral("\r\n"));
}

} // namespace


QString HostsFileController::hostsFilePath()
{
#ifdef Q_OS_WIN
	const QString systemRoot = qEnvironmentVariable("SystemRoot", QStringLiteral("C:\\Windows"));
	return systemRoot + QStringLiteral("\\System32\\drivers\\etc\\hosts");
#else
	return QStringLiteral("/etc/hosts");
#endif
}



QString HostsFileController::sanitizeDomain(const QString& rawInput)
{
	QString value = rawInput.trimmed().toLower();
	if (value.isEmpty())
	{
		return {};
	}

	if (value.contains(QStringLiteral("://")))
	{
		const QUrl url(value);
		value = url.host().toLower();
	}
	else
	{
		const int slashIdx = value.indexOf(QLatin1Char('/'));
		if (slashIdx >= 0)
		{
			value = value.left(slashIdx);
		}
		const int colonIdx = value.indexOf(QLatin1Char(':'));
		if (colonIdx >= 0)
		{
			value = value.left(colonIdx);
		}
	}

	while (value.startsWith(QLatin1Char('.')))
	{
		value.remove(0, 1);
	}
	while (value.endsWith(QLatin1Char('.')))
	{
		value.chop(1);
	}

	static const QRegularExpression validDomainRx(QStringLiteral("^[a-z0-9]([a-z0-9-]*[a-z0-9])?(\\.[a-z0-9]([a-z0-9-]*[a-z0-9])?)+$"));
	if (!validDomainRx.match(value).hasMatch())
	{
		return {};
	}

	return value;
}



void HostsFileController::flushDnsCache()
{
#ifdef Q_OS_WIN
	using DnsFlushFn = BOOL(WINAPI*)();
	if (HMODULE dnsApi = LoadLibraryW(L"dnsapi.dll"))
	{
		auto fn = reinterpret_cast<DnsFlushFn>(GetProcAddress(dnsApi, "DnsFlushResolverCache"));
		if (fn)
		{
			fn();
		}
		FreeLibrary(dnsApi);
	}
#else
	QProcess::startDetached(QStringLiteral("resolvectl"), {QStringLiteral("flush-caches")});
#endif
}



bool HostsFileController::applyBlockedDomains(const QStringList& domains)
{
	QSet<QString> uniqueDomains;
	for (const QString& raw : domains)
	{
		const QString clean = sanitizeDomain(raw);
		if (!clean.isEmpty())
		{
			uniqueDomains.insert(clean);
			if (!clean.startsWith(QStringLiteral("www.")))
			{
				uniqueDomains.insert(QStringLiteral("www.") + clean);
			}
		}
	}

	if (uniqueDomains.isEmpty())
	{
		return clearBlockedDomains();
	}

	QFile file(hostsFilePath());
	QString existingContent;
	if (file.open(QFile::ReadOnly | QFile::Text))
	{
		existingContent = QString::fromUtf8(file.readAll());
		file.close();
	}

	QString cleaned = stripVeyonBlock(existingContent);
	QStringList blockLines;
	blockLines.append(BeginMarker);

	QStringList sorted = uniqueDomains.values();
	sorted.sort();
	for (const QString& domain : std::as_const(sorted))
	{
		blockLines.append(QStringLiteral("0.0.0.0 ") + domain);
		blockLines.append(QStringLiteral(":: ") + domain);
	}
	blockLines.append(EndMarker);

	const QString newContent = (cleaned.isEmpty() ? QString() : cleaned + QStringLiteral("\r\n\r\n"))
							   + blockLines.join(QStringLiteral("\r\n")) + QStringLiteral("\r\n");

	if (!file.open(QFile::WriteOnly | QFile::Truncate | QFile::Text))
	{
		vWarning() << "HostsFileController: failed to write" << hostsFilePath() << file.errorString();
		return false;
	}

	file.write(newContent.toUtf8());
	file.close();

	flushDnsCache();
	m_hasBlockedDomains = true;
	vInfo() << "HostsFileController: blocked" << uniqueDomains.size() << "host entries";
	return true;
}



bool HostsFileController::clearBlockedDomains()
{
	QFile file(hostsFilePath());
	if (!file.open(QFile::ReadOnly | QFile::Text))
	{
		m_hasBlockedDomains = false;
		return false;
	}

	const QString existingContent = QString::fromUtf8(file.readAll());
	file.close();

	if (!existingContent.contains(BeginMarker))
	{
		m_hasBlockedDomains = false;
		return true;
	}

	const QString cleaned = stripVeyonBlock(existingContent) + QStringLiteral("\r\n");
	if (!file.open(QFile::WriteOnly | QFile::Truncate | QFile::Text))
	{
		vWarning() << "HostsFileController: failed to clean" << hostsFilePath() << file.errorString();
		return false;
	}

	file.write(cleaned.toUtf8());
	file.close();

	flushDnsCache();
	m_hasBlockedDomains = false;
	vInfo() << "HostsFileController: cleared blocked websites";
	return true;
}



bool HostsFileController::hasBlockedDomains() const
{
	return m_hasBlockedDomains;
}
