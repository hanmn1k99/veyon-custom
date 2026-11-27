// SPDX-FileCopyrightText: 2026 Veyon Custom Contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QSet>

#include "VeyonCore.h"
#include "WindowsSoftwareManager.h"

#ifdef Q_OS_WIN
#include <windows.h>
#endif


namespace
{

bool isValidMsiGuid(const QString& value)
{
	static const QRegularExpression guidRegex(
		QStringLiteral("^\\{[0-9A-Fa-f]{8}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{12}\\}$"));
	return guidRegex.match(value.trimmed()).hasMatch();
}

WindowsSoftwareManager::ExecutionResult runProcessSync(const QString& program,
													   const QStringList& args,
													   int timeoutMs,
													   bool acceptRebootExitCode)
{
	WindowsSoftwareManager::ExecutionResult result;

	QProcess process;
	process.setProcessChannelMode(QProcess::MergedChannels);
	process.start(program, args);

	if (!process.waitForStarted(30000))
	{
		result.exitCode = -1;
		result.message = QStringLiteral("Failed to start process: %1 (%2)").arg(program, process.errorString());
		return result;
	}

	if (!process.waitForFinished(timeoutMs))
	{
		process.kill();
		process.waitForFinished(5000);
		result.exitCode = -2;
		result.message = QStringLiteral("Process timed out after %1 seconds").arg(timeoutMs / 1000);
		return result;
	}

	result.exitCode = process.exitCode();
	const auto rawOutput = QString::fromLocal8Bit(process.readAll()).trimmed();
	result.message = rawOutput.left(1024);

	if (process.exitStatus() == QProcess::NormalExit &&
		(result.exitCode == 0 || (acceptRebootExitCode && (result.exitCode == 3010 || result.exitCode == 1641))))
	{
		result.success = true;
		if (result.exitCode == 3010 || result.exitCode == 1641)
		{
			result.message = QStringLiteral("Completed successfully (reboot required, code %1)").arg(result.exitCode);
		}
		else if (result.message.isEmpty())
		{
			result.message = QStringLiteral("Completed successfully");
		}
	}
	else if (result.message.isEmpty())
	{
		result.message = QStringLiteral("Process exited with code %1").arg(result.exitCode);
	}

	return result;
}

#ifdef Q_OS_WIN
QString readRegString(HKEY key, const wchar_t* valueName)
{
	DWORD type = 0;
	DWORD size = 0;
	if (RegQueryValueExW(key, valueName, nullptr, &type, nullptr, &size) != ERROR_SUCCESS ||
		(type != REG_SZ && type != REG_EXPAND_SZ) || size == 0)
	{
		return {};
	}

	std::wstring buffer(size / sizeof(wchar_t), L'\0');
	if (RegQueryValueExW(key, valueName, nullptr, &type,
						 reinterpret_cast<LPBYTE>(buffer.data()), &size) != ERROR_SUCCESS)
	{
		return {};
	}

	while (!buffer.empty() && buffer.back() == L'\0')
	{
		buffer.pop_back();
	}

	return QString::fromStdWString(buffer).trimmed();
}

DWORD readRegDword(HKEY key, const wchar_t* valueName, DWORD defaultVal = 0)
{
	DWORD type = 0;
	DWORD data = defaultVal;
	DWORD size = sizeof(DWORD);
	if (RegQueryValueExW(key, valueName, nullptr, &type,
						 reinterpret_cast<LPBYTE>(&data), &size) == ERROR_SUCCESS &&
		type == REG_DWORD)
	{
		return data;
	}
	return defaultVal;
}

void scanRegistryUninstallKey(HKEY rootKey, const wchar_t* subPath, REGSAM wowFlag,
							  QJsonArray& outList, QSet<QString>& seenKeys)
{
	HKEY hUninstall = nullptr;
	if (RegOpenKeyExW(rootKey, subPath, 0, KEY_READ | wowFlag, &hUninstall) != ERROR_SUCCESS)
	{
		return;
	}

	DWORD index = 0;
	wchar_t subKeyName[256];
	DWORD subKeyLen = 256;

	while (RegEnumKeyExW(hUninstall, index++, subKeyName, &subKeyLen,
						 nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS)
	{
		HKEY hApp = nullptr;
		if (RegOpenKeyExW(hUninstall, subKeyName, 0, KEY_READ | wowFlag, &hApp) == ERROR_SUCCESS)
		{
			const QString displayName = readRegString(hApp, L"DisplayName");
			const DWORD systemComponent = readRegDword(hApp, L"SystemComponent", 0);
			const QString parentKey = readRegString(hApp, L"ParentKeyName");
			const QString uninstallStr = readRegString(hApp, L"UninstallString");
			const QString quietUninstallStr = readRegString(hApp, L"QuietUninstallString");

			if (!displayName.isEmpty() && systemComponent == 0 && parentKey.isEmpty() &&
				(!uninstallStr.isEmpty() || !quietUninstallStr.isEmpty()))
			{
				SoftwareEntry entry;
				entry.name = displayName;
				entry.version = readRegString(hApp, L"DisplayVersion");
				entry.publisher = readRegString(hApp, L"Publisher");
				entry.uninstallString = uninstallStr;
				entry.quietUninstallString = quietUninstallStr;

				const QString keyNameStr = QString::fromWCharArray(subKeyName);
				const DWORD windowsInstaller = readRegDword(hApp, L"WindowsInstaller", 0);
				if (windowsInstaller == 1 && isValidMsiGuid(keyNameStr))
				{
					entry.isMsi = true;
					entry.productCode = keyNameStr;
				}

				const QString dedupKey = entry.aggregationKey();
				if (!seenKeys.contains(dedupKey))
				{
					seenKeys.insert(dedupKey);
					outList.append(entry.toJson());
				}
			}

			RegCloseKey(hApp);
		}

		subKeyLen = 256;
	}

	RegCloseKey(hUninstall);
}
#endif

} // namespace


QJsonArray WindowsSoftwareManager::enumerateInstalledSoftware()
{
	QJsonArray result;

#ifdef Q_OS_WIN
	QSet<QString> seenKeys;
	constexpr auto uninstallPath = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall";

	scanRegistryUninstallKey(HKEY_LOCAL_MACHINE, uninstallPath, KEY_WOW64_64KEY, result, seenKeys);
	scanRegistryUninstallKey(HKEY_LOCAL_MACHINE, uninstallPath, KEY_WOW64_32KEY, result, seenKeys);
#endif

	return result;
}



WindowsSoftwareManager::ExecutionResult WindowsSoftwareManager::installPackage(const QString& packageSource,
																			   const QString& silentArgs,
																			   bool isWinget,
																			   int timeoutMs)
{
	if (isWinget)
	{
		QStringList args{
			QStringLiteral("install"),
			QStringLiteral("--id"), packageSource.trimmed(),
			QStringLiteral("--silent"),
			QStringLiteral("--accept-package-agreements"),
			QStringLiteral("--accept-source-agreements")
		};
		if (!silentArgs.trimmed().isEmpty())
		{
			args.append(QProcess::splitCommand(silentArgs));
		}

		vInfo() << "SoftwareManagement: installing via winget:" << packageSource;
		return runProcessSync(QStringLiteral("winget.exe"), args, timeoutMs, true);
	}

	const QFileInfo fi(packageSource);
	if (!fi.exists())
	{
		return {false, -1, QStringLiteral("Installer file not found: %1").arg(packageSource)};
	}

	if (fi.suffix().compare(QStringLiteral("msi"), Qt::CaseInsensitive) == 0)
	{
		QStringList args{QStringLiteral("/i"), fi.absoluteFilePath()};
		const auto customArgs = QProcess::splitCommand(silentArgs);
		if (customArgs.isEmpty())
		{
			args << QStringLiteral("/qn") << QStringLiteral("/norestart");
		}
		else
		{
			args.append(customArgs);
		}

		vInfo() << "SoftwareManagement: installing MSI:" << fi.absoluteFilePath() << args;
		return runProcessSync(QStringLiteral("msiexec.exe"), args, timeoutMs, true);
	}

	const auto args = QProcess::splitCommand(silentArgs);
	vInfo() << "SoftwareManagement: installing EXE:" << fi.absoluteFilePath() << args;
	return runProcessSync(fi.absoluteFilePath(), args, timeoutMs, true);
}



WindowsSoftwareManager::ExecutionResult WindowsSoftwareManager::uninstallPackage(const SoftwareEntry& entry,
																				 const QString& extraSilentArgs,
																				 int timeoutMs)
{
	if (entry.isMsi && isValidMsiGuid(entry.productCode))
	{
		QStringList args{
			QStringLiteral("/x"), entry.productCode,
			QStringLiteral("/qn"),
			QStringLiteral("/norestart")
		};
		vInfo() << "SoftwareManagement: uninstalling MSI:" << entry.name << entry.productCode;
		return runProcessSync(QStringLiteral("msiexec.exe"), args, timeoutMs, true);
	}

	QString cmdLine = !entry.quietUninstallString.isEmpty()
						  ? entry.quietUninstallString
						  : entry.uninstallString;

	if (cmdLine.isEmpty())
	{
		return {false, -1, QStringLiteral("No uninstall command available for %1").arg(entry.name)};
	}

	QStringList parts = QProcess::splitCommand(cmdLine);
	if (parts.isEmpty())
	{
		return {false, -1, QStringLiteral("Failed to parse uninstall command: %1").arg(cmdLine)};
	}

	const QString program = parts.takeFirst();
	if (entry.quietUninstallString.isEmpty() && !extraSilentArgs.trimmed().isEmpty())
	{
		parts.append(QProcess::splitCommand(extraSilentArgs));
	}

	vInfo() << "SoftwareManagement: uninstalling:" << entry.name << program << parts;
	return runProcessSync(program, parts, timeoutMs, true);
}
