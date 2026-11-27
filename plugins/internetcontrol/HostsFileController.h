// SPDX-FileCopyrightText: 2026 Veyon Custom Contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QStringList>

class HostsFileController
{
public:
	HostsFileController() = default;
	~HostsFileController() = default;

	bool applyBlockedDomains(const QStringList& domains);
	bool clearBlockedDomains();
	bool hasBlockedDomains() const;

	static QString sanitizeDomain(const QString& rawInput);

private:
	static QString hostsFilePath();
	static void flushDnsCache();

	bool m_hasBlockedDomains{false};
};
