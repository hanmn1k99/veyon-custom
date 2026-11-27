// SPDX-FileCopyrightText: 2026 Veyon Custom Contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QString>

class WindowsFirewallController
{
public:
	WindowsFirewallController() = default;
	~WindowsFirewallController() = default;

	bool blockInternet(bool allowLan = true);
	bool unblockInternet();
	bool isBlocked() const;

private:
	bool m_blocked{false};
};
