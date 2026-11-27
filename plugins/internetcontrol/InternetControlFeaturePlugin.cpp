// SPDX-FileCopyrightText: 2026 Veyon Custom Contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include "ComputerControlInterface.h"
#include "InternetControlFeaturePlugin.h"
#include "VeyonMasterInterface.h"
#include "VeyonServerInterface.h"
#include "WebsiteFilterDialog.h"


InternetControlFeaturePlugin::InternetControlFeaturePlugin(QObject* parent) :
	QObject(parent),
	m_internetMenuFeature(QStringLiteral("InternetControlMenu"),
						  Feature::Flag::Action | Feature::Flag::Master,
						  Feature::Uid("d9b8c7a6-5e4f-4a3b-9c2d-1e0f9a8b7c6d"),
						  Feature::Uid(),
						  tr("Internet Control"), {},
						  tr("Block/unblock full internet access or block specific websites on student computers."),
						  QStringLiteral(":/desktopservices/internet-web-browser.png")),
	m_blockAllInternetFeature(QStringLiteral("BlockAllInternet"),
							  Feature::Flag::Action | Feature::Flag::AllComponents,
							  Feature::Uid("e4a9d1b7-8c65-4fac-8b47-5d0f1a2b3c45"),
							  m_internetMenuFeature.uid(),
							  tr("Block all internet (keep LAN)"), {},
							  tr("Block all public internet traffic while keeping LAN and Veyon connections active."),
							  QStringLiteral(":/desktopservices/internet-web-browser.png")),
	m_unblockAllInternetFeature(QStringLiteral("UnblockAllInternet"),
								Feature::Flag::Action | Feature::Flag::AllComponents,
								Feature::Uid("e5b0e2c8-9d76-40bd-9c58-6e1f2a3b4c56"),
								m_internetMenuFeature.uid(),
								tr("Unblock internet"), {},
								tr("Restore full internet access on selected computers."),
								QStringLiteral(":/desktopservices/internet-web-browser.png")),
	m_blockWebsitesFeature(QStringLiteral("BlockSpecificWebsites"),
						   Feature::Flag::Action | Feature::Flag::AllComponents,
						   Feature::Uid("e6c1f3d9-ae87-41ce-ad69-7f2a3b4c5d67"),
						   m_internetMenuFeature.uid(),
						   tr("Block specific websites..."), {},
						   tr("Choose specific website domains to block on selected computers."),
						   QStringLiteral(":/core/document-edit.png")),
	m_unblockWebsitesFeature(QStringLiteral("UnblockSpecificWebsites"),
							 Feature::Flag::Action | Feature::Flag::AllComponents,
							 Feature::Uid("e7d204ea-bf98-42df-be7a-803b4c5d6e78"),
							 m_internetMenuFeature.uid(),
							 tr("Unblock specific websites"), {},
							 tr("Remove all website domain blocks on selected computers."),
							 QStringLiteral(":/desktopservices/internet-web-browser.png")),
	m_features({m_internetMenuFeature, m_blockAllInternetFeature, m_unblockAllInternetFeature,
				m_blockWebsitesFeature, m_unblockWebsitesFeature})
{
	// Failsafe: ensure internet & websites are unblocked when Veyon Service starts
	if (VeyonCore::component() == VeyonCore::Component::Service)
	{
		connect(VeyonCore::instance(), &VeyonCore::initialized,
				this, [this]() {
			m_firewallController.unblockInternet();
			m_hostsController.clearBlockedDomains();
		});
	}
}



InternetControlFeaturePlugin::~InternetControlFeaturePlugin()
{
	if (VeyonCore::component() == VeyonCore::Component::Service)
	{
		if (m_firewallController.isBlocked())
		{
			m_firewallController.unblockInternet();
		}
		if (m_hostsController.hasBlockedDomains())
		{
			m_hostsController.clearBlockedDomains();
		}
	}
}



bool InternetControlFeaturePlugin::controlFeature(Feature::Uid featureUid, Operation operation,
												  const QVariantMap& arguments,
												  const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (hasFeature(featureUid) == false || operation != Operation::Start)
	{
		return false;
	}

	auto targetInterfaces = computerControlInterfaces;
	targetInterfaces.removeLocalHostInterfaces();

	if (featureUid == m_blockAllInternetFeature.uid())
	{
		const bool allowLan = arguments.value(argToString(Argument::AllowLan), true).toBool();
		sendFeatureMessage(FeatureMessage{m_blockAllInternetFeature.uid(), FeatureCommand::BlockInternet}
							   .addArgument(Argument::AllowLan, allowLan),
						   targetInterfaces);
		return true;
	}

	if (featureUid == m_unblockAllInternetFeature.uid())
	{
		sendFeatureMessage(FeatureMessage{m_blockAllInternetFeature.uid(), FeatureCommand::UnblockInternet},
						   computerControlInterfaces);
		return true;
	}

	if (featureUid == m_blockWebsitesFeature.uid())
	{
		const auto domains = arguments.value(argToString(Argument::Domains)).toStringList();
		sendFeatureMessage(FeatureMessage{m_blockWebsitesFeature.uid(), FeatureCommand::BlockWebsites}
							   .addArgument(Argument::Domains, domains),
						   targetInterfaces);
		return true;
	}

	if (featureUid == m_unblockWebsitesFeature.uid())
	{
		sendFeatureMessage(FeatureMessage{m_blockWebsitesFeature.uid(), FeatureCommand::UnblockWebsites},
						   computerControlInterfaces);
		return true;
	}

	return false;
}



bool InternetControlFeaturePlugin::startFeature(VeyonMasterInterface& master, const Feature& feature,
												const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (feature == m_blockWebsitesFeature)
	{
		WebsiteFilterDialog dialog(computerControlInterfaces.size(), master.mainWindow());
		if (dialog.exec() == QDialog::Accepted)
		{
			if (dialog.selectedAction() == WebsiteFilterDialog::Action::ApplyBlock)
			{
				return controlFeature(m_blockWebsitesFeature.uid(), Operation::Start,
									  {{argToString(Argument::Domains), dialog.checkedDomains()}},
									  computerControlInterfaces);
			}
			if (dialog.selectedAction() == WebsiteFilterDialog::Action::ClearBlock)
			{
				return controlFeature(m_unblockWebsitesFeature.uid(), Operation::Start, {},
									  computerControlInterfaces);
			}
		}
		return true;
	}

	return controlFeature(feature.uid(), Operation::Start, {}, computerControlInterfaces);
}



bool InternetControlFeaturePlugin::handleFeatureMessage(VeyonServerInterface& server,
														const MessageContext& messageContext,
														const FeatureMessage& message)
{
	Q_UNUSED(server)
	Q_UNUSED(messageContext)

	if (message.featureUid() == m_blockAllInternetFeature.uid())
	{
		switch (message.command<FeatureCommand>())
		{
		case FeatureCommand::BlockInternet:
			m_firewallController.blockInternet(message.argument(Argument::AllowLan).toBool());
			return true;

		case FeatureCommand::UnblockInternet:
			m_firewallController.unblockInternet();
			return true;

		default:
			break;
		}
	}

	if (message.featureUid() == m_blockWebsitesFeature.uid())
	{
		switch (message.command<FeatureCommand>())
		{
		case FeatureCommand::BlockWebsites:
			m_hostsController.applyBlockedDomains(message.argument(Argument::Domains).toStringList());
			return true;

		case FeatureCommand::UnblockWebsites:
			m_hostsController.clearBlockedDomains();
			return true;

		default:
			break;
		}
	}

	return false;
}



bool InternetControlFeaturePlugin::isFeatureActive(VeyonServerInterface& server, Feature::Uid featureUid) const
{
	Q_UNUSED(server)

	if (featureUid == m_blockAllInternetFeature.uid())
	{
		return m_firewallController.isBlocked();
	}

	if (featureUid == m_blockWebsitesFeature.uid())
	{
		return m_hostsController.hasBlockedDomains();
	}

	return false;
}
