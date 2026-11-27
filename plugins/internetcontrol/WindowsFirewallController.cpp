// SPDX-FileCopyrightText: 2026 Veyon Custom Contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "WindowsFirewallController.h"
#include "VeyonCore.h"

#ifdef Q_OS_WIN
#include <windows.h>
#include <initguid.h>
#include <netfw.h>
#include <oleauto.h>
#include <QStringList>

namespace
{

constexpr auto RuleGroupName = L"VeyonInternetControl";
constexpr auto RuleBlockIpv4Name = L"Veyon Block Public Internet (IPv4)";
constexpr auto RuleBlockIpv6Name = L"Veyon Block Public Internet (IPv6)";

// Public IPv4 address ranges (excludes RFC1918 LAN 10/8, 172.16/12, 192.168/16,
// loopback 127/8, link-local 169.254/16, and multicast/reserved >= 224.0.0.0).
// In Windows Firewall, Block rules override Allow rules, so targeting only public
// internet ranges guarantees Veyon Master, LAN services, and local DNS stay reachable.
constexpr auto PublicIpv4Ranges =
	L"1.0.0.0-9.255.255.255,"
	L"11.0.0.0-126.255.255.255,"
	L"128.0.0.0-169.253.255.255,"
	L"169.255.0.0-172.15.255.255,"
	L"172.32.0.0-192.167.255.255,"
	L"192.169.0.0-223.255.255.255";

// Global unicast IPv6 range (excludes loopback ::1, link-local fe80::/10, unique-local fc00::/7)
constexpr auto PublicIpv6Ranges = L"2000::/3";

class ComInitializer
{
public:
	ComInitializer()
	{
		const HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
		m_initialized = SUCCEEDED(hr);
	}

	~ComInitializer()
	{
		if (m_initialized)
		{
			CoUninitialize();
		}
	}

private:
	bool m_initialized{false};
};

bool addOutboundBlockRule(INetFwRules* rules, const wchar_t* name, const wchar_t* remoteAddresses)
{
	INetFwRule* rule = nullptr;
	HRESULT hr = CoCreateInstance(CLSID_NetFwRule, nullptr, CLSCTX_INPROC_SERVER,
								  IID_INetFwRule, reinterpret_cast<void**>(&rule));
	if (FAILED(hr) || !rule)
	{
		vWarning() << "Failed to create NetFwRule instance:" << Qt::hex << hr;
		return false;
	}

	BSTR bName = SysAllocString(name);
	BSTR bDesc = SysAllocString(L"Managed by Veyon InternetControl plugin");
	BSTR bGroup = SysAllocString(RuleGroupName);
	BSTR bRemote = SysAllocString(remoteAddresses);

	rule->put_Name(bName);
	rule->put_Description(bDesc);
	rule->put_Grouping(bGroup);
	rule->put_Direction(NET_FW_RULE_DIR_OUT);
	rule->put_Action(NET_FW_ACTION_BLOCK);
	rule->put_Protocol(256); // NET_FW_IP_PROTOCOL_ANY
	rule->put_Profiles(NET_FW_PROFILE2_ALL);
	rule->put_RemoteAddresses(bRemote);
	rule->put_Enabled(VARIANT_TRUE);

	hr = rules->Add(rule);

	SysFreeString(bName);
	SysFreeString(bDesc);
	SysFreeString(bGroup);
	SysFreeString(bRemote);
	rule->Release();

	if (FAILED(hr))
	{
		vWarning() << "Failed to add Windows Firewall rule" << QString::fromWCharArray(name) << Qt::hex << hr;
		return false;
	}

	return true;
}

void removeRulesByName(INetFwRules* rules, const wchar_t* name)
{
	BSTR bName = SysAllocString(name);
	rules->Remove(bName);
	SysFreeString(bName);
}

} // namespace
#endif


bool WindowsFirewallController::blockInternet(bool allowLan)
{
	Q_UNUSED(allowLan)

#ifdef Q_OS_WIN
	ComInitializer com;

	INetFwPolicy2* policy = nullptr;
	HRESULT hr = CoCreateInstance(CLSID_NetFwPolicy2, nullptr, CLSCTX_INPROC_SERVER,
								  IID_INetFwPolicy2, reinterpret_cast<void**>(&policy));
	if (FAILED(hr) || !policy)
	{
		vWarning() << "Failed to create NetFwPolicy2 instance:" << Qt::hex << hr;
		return false;
	}

	INetFwRules* rules = nullptr;
	hr = policy->get_Rules(&rules);
	if (FAILED(hr) || !rules)
	{
		vWarning() << "Failed to get Windows Firewall rules:" << Qt::hex << hr;
		policy->Release();
		return false;
	}

	// Clean any stale rules first
	removeRulesByName(rules, RuleBlockIpv4Name);
	removeRulesByName(rules, RuleBlockIpv6Name);

	const bool okV4 = addOutboundBlockRule(rules, RuleBlockIpv4Name, PublicIpv4Ranges);
	const bool okV6 = addOutboundBlockRule(rules, RuleBlockIpv6Name, PublicIpv6Ranges);

	rules->Release();
	policy->Release();

	m_blocked = okV4 && okV6;
	vInfo() << "InternetControl: blocked public internet, success =" << m_blocked;
	return m_blocked;
#else
	vWarning() << "InternetControl: WindowsFirewallController is only supported on Windows";
	return false;
#endif
}



bool WindowsFirewallController::unblockInternet()
{
#ifdef Q_OS_WIN
	ComInitializer com;

	INetFwPolicy2* policy = nullptr;
	HRESULT hr = CoCreateInstance(CLSID_NetFwPolicy2, nullptr, CLSCTX_INPROC_SERVER,
								  IID_INetFwPolicy2, reinterpret_cast<void**>(&policy));
	if (FAILED(hr) || !policy)
	{
		return false;
	}

	INetFwRules* rules = nullptr;
	hr = policy->get_Rules(&rules);
	if (SUCCEEDED(hr) && rules)
	{
		removeRulesByName(rules, RuleBlockIpv4Name);
		removeRulesByName(rules, RuleBlockIpv6Name);
		rules->Release();
	}

	policy->Release();
	m_blocked = false;
	vInfo() << "InternetControl: unblocked public internet";
	return true;
#else
	m_blocked = false;
	return true;
#endif
}



bool WindowsFirewallController::isBlocked() const
{
	return m_blocked;
}
