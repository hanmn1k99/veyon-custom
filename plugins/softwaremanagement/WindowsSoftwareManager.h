// SPDX-FileCopyrightText: 2026 Veyon Custom Contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QJsonArray>
#include <QString>

#include "SoftwareEntry.h"

class WindowsSoftwareManager
{
public:
	struct ExecutionResult
	{
		bool success{false};
		int exitCode{-1};
		QString message;
	};

	static QJsonArray enumerateInstalledSoftware();

	static ExecutionResult installPackage(const QString& packageSource,
										  const QString& silentArgs,
										  bool isWinget,
										  int timeoutMs = 15 * 60 * 1000);

	static ExecutionResult uninstallPackage(const SoftwareEntry& entry,
											const QString& extraSilentArgs = {},
											int timeoutMs = 15 * 60 * 1000);
};
