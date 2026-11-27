// SPDX-FileCopyrightText: 2026 Veyon Custom Contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include "FeatureProviderInterface.h"
#include "HostsFileController.h"
#include "WindowsFirewallController.h"

class InternetControlFeaturePlugin : public QObject, FeatureProviderInterface, PluginInterface
{
	Q_OBJECT
	Q_PLUGIN_METADATA(IID "io.veyon.Veyon.Plugins.InternetControl")
	Q_INTERFACES(PluginInterface FeatureProviderInterface)
public:
	enum class FeatureCommand {
		BlockInternet,
		UnblockInternet,
		BlockWebsites,
		UnblockWebsites
	};
	Q_ENUM(FeatureCommand)

	enum class Argument {
		AllowLan,
		Domains
	};
	Q_ENUM(Argument)

	explicit InternetControlFeaturePlugin(QObject* parent = nullptr);
	~InternetControlFeaturePlugin() override;

	Plugin::Uid uid() const override
	{
		return Plugin::Uid{QStringLiteral("d3f8c0a6-7b54-4e9b-9a36-4c9e0f1a2b34")};
	}

	QVersionNumber version() const override
	{
		return QVersionNumber(1, 1);
	}

	QString name() const override
	{
		return QStringLiteral("InternetControl");
	}

	QString description() const override
	{
		return tr("Block or allow internet access and specific websites on client computers");
	}

	QString vendor() const override
	{
		return QStringLiteral("Veyon Custom");
	}

	QString copyright() const override
	{
		return QStringLiteral("Veyon Custom Contributors");
	}

	const FeatureList& featureList() const override
	{
		return m_features;
	}

	bool controlFeature(Feature::Uid featureUid, Operation operation, const QVariantMap& arguments,
						const ComputerControlInterfaceList& computerControlInterfaces) override;

	bool startFeature(VeyonMasterInterface& master, const Feature& feature,
					  const ComputerControlInterfaceList& computerControlInterfaces) override;

	bool handleFeatureMessage(VeyonServerInterface& server,
							  const MessageContext& messageContext,
							  const FeatureMessage& message) override;

	bool isFeatureActive(VeyonServerInterface& server, Feature::Uid featureUid) const override;

private:
	const Feature m_internetMenuFeature;
	const Feature m_blockAllInternetFeature;
	const Feature m_unblockAllInternetFeature;
	const Feature m_blockWebsitesFeature;
	const Feature m_unblockWebsitesFeature;
	const FeatureList m_features;

	WindowsFirewallController m_firewallController;
	HostsFileController m_hostsController;
};
