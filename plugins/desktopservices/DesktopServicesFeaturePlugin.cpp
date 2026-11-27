// SPDX-FileCopyrightText: 2017-2026 Tobias Junghans <tobydox@veyon.io>
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QCoreApplication>
#include <QDesktopServices>
#include <QKeyEvent>
#include <QMenu>
#include <QToolButton>
#include <QUrl>

#include "ComputerControlInterface.h"
#include "DesktopServicesConfigurationPage.h"
#include "DesktopServicesFeaturePlugin.h"
#include "FeatureWorkerManager.h"
#include "ObjectManager.h"
#include "OpenWebsiteDialog.h"
#include "PlatformCoreFunctions.h"
#include "PlatformUserFunctions.h"
#include "QuickLaunchManagerDialog.h"
#include "StartAppDialog.h"
#include "VeyonConfiguration.h"
#include "VeyonMasterInterface.h"
#include "VeyonServerInterface.h"


DesktopServicesFeaturePlugin::DesktopServicesFeaturePlugin(QObject* parent) :
	QObject(parent),
	m_configuration(&VeyonCore::config()),
	m_quickLaunchFeature(QStringLiteral("QuickLaunch"),
						 Feature::Flag::Action | Feature::Flag::Master,
						 Feature::Uid("b1d6a8e4-5f32-4c79-9e14-2a7c8d9e0f12"),
						 Feature::Uid(),
						 tr("Quick Launch"), {},
						 tr("Click this button to start applications, open websites or manage your quick launch menu."),
						 QStringLiteral(":/desktopservices/preferences-desktop-launch-feedback.png")),
	m_manageQuickLaunchFeature(QStringLiteral("ManageQuickLaunch"),
							   Feature::Flag::Action | Feature::Flag::Master,
							   Feature::Uid("c2e7b9f5-6a43-4d8a-8f25-3b8d9e0f1a23"),
							   m_quickLaunchFeature.uid(),
							   tr("Manage Quick Launch..."), {},
							   tr("Configure saved applications and websites directly without opening Veyon Configurator."),
							   QStringLiteral(":/core/document-edit.png")),
	m_startAppFeature(QStringLiteral("StartApp"),
					  Feature::Flag::Action | Feature::Flag::AllComponents | Feature::Flag::Meta,
					  Feature::Uid("da9ca56a-b2ad-4fff-8f8a-929b2927b442"),
					  Feature::Uid(),
					  tr("Start application"), {},
					  tr("Click this button to start an application on all computers."),
					  QStringLiteral(":/desktopservices/preferences-desktop-launch-feedback.png")),
	m_openWebsiteFeature(QStringLiteral("OpenWebsite"),
						 Feature::Flag::Action | Feature::Flag::AllComponents | Feature::Flag::Meta,
						 Feature::Uid("8a11a75d-b3db-48b6-b9cb-f8422ddd5b0c"),
						 Feature::Uid(),
						 tr("Open website"), {},
						 tr("Click this button to open a website on all computers."),
						 QStringLiteral(":/desktopservices/internet-web-browser.png")),
	m_features({m_quickLaunchFeature, m_manageQuickLaunchFeature, m_startAppFeature, m_openWebsiteFeature})
{
	connect(VeyonCore::instance(), &VeyonCore::applicationLoaded,
			this, &DesktopServicesFeaturePlugin::updateFeatures);
}



void DesktopServicesFeaturePlugin::upgrade(const QVersionNumber& oldVersion)
{
	if (oldVersion < QVersionNumber(2, 0) &&
		m_configuration.legacyPredefinedPrograms().isEmpty() == false)
	{
		m_configuration.setPredefinedApplications(m_configuration.legacyPredefinedPrograms());
	}
}



bool DesktopServicesFeaturePlugin::controlFeature(Feature::Uid featureUid, Operation operation, const QVariantMap& arguments,
												  const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (operation != Operation::Start)
	{
		return false;
	}

	if (featureUid == m_startAppFeature.uid())
	{
		const auto apps = arguments.value(argToString(Argument::Applications)).toStringList();

		sendFeatureMessage(FeatureMessage{featureUid, FeatureMessage::Command::Default}
							   .addArgument(Argument::Applications, apps),
						   computerControlInterfaces);

		return true;
	}

	if (featureUid == m_openWebsiteFeature.uid())
	{
		const auto websites = arguments.value(argToString(Argument::WebsiteUrls)).toStringList();

		sendFeatureMessage(FeatureMessage{featureUid, FeatureMessage::Command::Default}
							   .addArgument(Argument::WebsiteUrls, websites),
						   computerControlInterfaces);

		return true;
	}

	return false;
}



bool DesktopServicesFeaturePlugin::startFeature(VeyonMasterInterface& master, const Feature& feature,
												const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (feature == m_manageQuickLaunchFeature)
	{
		executeManageQuickLaunchDialog(master);
	}
	else if (feature == m_startAppFeature)
	{
		executeStartAppDialog(master, computerControlInterfaces);
	}
	else if (feature == m_openWebsiteFeature)
	{
		executeOpenWebsiteDialog(master, computerControlInterfaces);
	}
	else if (m_predefinedAppsFeatures.contains(feature))
	{
		sendFeatureMessage(FeatureMessage(m_startAppFeature.uid(), FeatureMessage::Command::Default).addArgument(Argument::Applications, predefinedServicePath(feature.uid())),
						   computerControlInterfaces);
	}
	else if (m_predefinedWebsitesFeatures.contains(feature))
	{
		sendFeatureMessage(FeatureMessage(m_openWebsiteFeature.uid(), FeatureMessage::Command::Default).addArgument(Argument::WebsiteUrls, predefinedServicePath(feature.uid())),
						   computerControlInterfaces);
	}
	else
	{
		return false;
	}

	return true;
}



bool DesktopServicesFeaturePlugin::handleFeatureMessage(VeyonServerInterface& server,
														const MessageContext& messageContext,
														const FeatureMessage& message)
{
	Q_UNUSED(messageContext)

	if (message.featureUid() == m_startAppFeature.uid())
	{
		const auto apps = message.argument(Argument::Applications).toStringList();
		for (const auto& app : apps)
		{
			runApplicationAsUser(app);
		}
	}
	else if (message.featureUid() == m_openWebsiteFeature.uid())
	{
		// forward message to worker running with user privileges
		server.featureWorkerManager().sendMessageToUnmanagedSessionWorker(message);
	}
	else
	{
		return false;
	}

	return true;
}



bool DesktopServicesFeaturePlugin::handleFeatureMessage(VeyonWorkerInterface& worker, const FeatureMessage& message)
{
	Q_UNUSED(worker)

	if (message.featureUid() == m_openWebsiteFeature.uid())
	{
		// a list (master, controlFeature()) or a single string (predefined websites)
		const auto websites = message.argument(Argument::WebsiteUrls).toStringList();
		for (const auto& website : websites)
		{
			openWebsite(website);
		}
		QCoreApplication::quit();
		return true;
	}

	return false;
}



ConfigurationPage* DesktopServicesFeaturePlugin::createConfigurationPage()
{
	return new DesktopServicesConfigurationPage(m_configuration);
}



bool DesktopServicesFeaturePlugin::eventFilter(QObject* object, QEvent* event)
{
	auto menu = qobject_cast<QMenu*>(object);
	auto master = VeyonCore::instance()->findChild<VeyonMasterInterface*>();

	if (master != nullptr &&
		menu != nullptr &&
		menu->activeAction() != nullptr &&
		event->type() == QEvent::KeyPress &&
		static_cast<QKeyEvent*>(event)->key() == Qt::Key_Delete)
	{
		DesktopServicesConfiguration userConfig(master->userConfigurationObject());

		if (menu->objectName() == m_quickLaunchFeature.name())
		{
			const auto actionUid = DesktopServiceObject::Uid(menu->activeAction()->objectName());

			ObjectManager<DesktopServiceObject> appManager(userConfig.predefinedApplications());
			appManager.remove(actionUid);
			userConfig.setPredefinedApplications(appManager.objects());

			ObjectManager<DesktopServiceObject> webManager(userConfig.predefinedWebsites());
			webManager.remove(actionUid);
			userConfig.setPredefinedWebsites(webManager.objects());
		}

		userConfig.flushStore();

		QTimer::singleShot(0, this, &DesktopServicesFeaturePlugin::updateFeatures);
		QTimer::singleShot(0, this, [=, this]() { openMenu(menu->objectName()); });

		return true;
	}

	return QObject::eventFilter(object, event);
}



void DesktopServicesFeaturePlugin::updateFeatures()
{
	updatePredefinedApplicationFeatures();
	updatePredefinedWebsiteFeatures();

	m_features = FeatureList({m_quickLaunchFeature}) +
		m_predefinedAppsFeatures + m_predefinedWebsitesFeatures +
		FeatureList({m_manageQuickLaunchFeature, m_startAppFeature, m_openWebsiteFeature});

	auto master = VeyonCore::instance()->findChild<VeyonMasterInterface*>();
	if (master)
	{
		master->reloadSubFeatures();

		auto quickLaunchButton = master->mainWindow()->findChild<QToolButton*>(m_quickLaunchFeature.name());
		if (quickLaunchButton && quickLaunchButton->menu())
		{
			quickLaunchButton->menu()->installEventFilter(this);
		}
	}
}



void DesktopServicesFeaturePlugin::openMenu(const QString& objectName)
{
	auto master = VeyonCore::instance()->findChild<VeyonMasterInterface*>();
	if (master)
	{
		auto button = master->mainWindow()->findChild<QToolButton*>(objectName);
		if (button && button->menu())
		{
			button->showMenu();
		}
	}
}



void DesktopServicesFeaturePlugin::executeStartAppDialog(VeyonMasterInterface& master,
														 const ComputerControlInterfaceList& computerControlInterfaces)
{
	StartAppDialog startAppDialog(master.mainWindow());

	if (startAppDialog.exec() == QDialog::Accepted)
	{
		startApp(startAppDialog.apps(),
				 startAppDialog.remember() ? startAppDialog.presetName() : QString{},
				 master, computerControlInterfaces);
	}
}



void DesktopServicesFeaturePlugin::startApp(const QString& app, const QString& saveItemName,
											VeyonMasterInterface& master,
											const ComputerControlInterfaceList& computerControlInterfaces)
{
	controlFeature(m_startAppFeature.uid(), Operation::Start,
				   {{argToString(Argument::Applications), app.split(QLatin1Char('\n'))}},
				   computerControlInterfaces);

	if (saveItemName.isEmpty() == false)
	{
		DesktopServicesConfiguration userConfig(master.userConfigurationObject());

		ObjectManager<DesktopServiceObject> objectManager(userConfig.predefinedApplications());
		objectManager.add(DesktopServiceObject(DesktopServiceObject::Type::Application,
											   saveItemName, app));
		userConfig.setPredefinedApplications(objectManager.objects());
		userConfig.flushStore();

		updateFeatures();
	}
}



void DesktopServicesFeaturePlugin::executeOpenWebsiteDialog(VeyonMasterInterface& master,
															const ComputerControlInterfaceList& computerControlInterfaces)
{
	OpenWebsiteDialog openWebsiteDialog(master.mainWindow());

	if (openWebsiteDialog.exec() == QDialog::Accepted)
	{
		openWebsite(openWebsiteDialog.website(),
					openWebsiteDialog.remember() ? openWebsiteDialog.presetName() : QString{},
					master, computerControlInterfaces);
	}
}



void DesktopServicesFeaturePlugin::openWebsite(const QString& website, const QString& saveItemName,
											   VeyonMasterInterface& master,
											   const ComputerControlInterfaceList& computerControlInterfaces)
{
	controlFeature(m_openWebsiteFeature.uid(), Operation::Start,
				   {{argToString(Argument::WebsiteUrls), website}},
				   computerControlInterfaces);

	if (saveItemName.isEmpty() == false)
	{
		DesktopServicesConfiguration userConfig(master.userConfigurationObject());

		ObjectManager<DesktopServiceObject> objectManager(userConfig.predefinedWebsites());
		objectManager.add(DesktopServiceObject(DesktopServiceObject::Type::Website,
											   saveItemName, website));
		userConfig.setPredefinedWebsites(objectManager.objects());
		userConfig.flushStore();

		updateFeatures();
	}
}



void DesktopServicesFeaturePlugin::executeManageQuickLaunchDialog(VeyonMasterInterface& master)
{
	DesktopServicesConfiguration userConfig(master.userConfigurationObject());

	QuickLaunchManagerDialog dialog(userConfig.predefinedApplications(),
									userConfig.predefinedWebsites(),
									master.mainWindow());

	if (dialog.exec() == QDialog::Accepted)
	{
		userConfig.setPredefinedApplications(dialog.applications());
		userConfig.setPredefinedWebsites(dialog.websites());
		userConfig.flushStore();

		updateFeatures();
	}
}



void DesktopServicesFeaturePlugin::runApplicationAsUser(const QString& commandLine)
{
	vDebug() << "launching" << commandLine;

	QString program;
	QStringList parameters;

	// parse command line format "C:\Program Files\..." -foo -bar
	if (commandLine.startsWith(QLatin1Char('"')) && commandLine.count(QLatin1Char('"')) > 1)
	{
		const auto commandLineSplit = commandLine.split(QLatin1Char('"'));
		program = commandLineSplit.value(1);
		parameters = commandLine.mid(program.size() + 2).split(QLatin1Char(' '));
	}
	// parse command line format program.exe -foo -bar
	else if (commandLine.contains(QLatin1Char(' ')))
	{
		const auto commandLineSplit = commandLine.split(QLatin1Char(' '));
		program = commandLineSplit.first();
		parameters = commandLineSplit.mid(1);
	}
	else
	{
		// no arguments so use command line as program name
		program = commandLine;
	}

	VeyonCore::platform().coreFunctions().runProgramAsUser(program, parameters,
														   VeyonCore::platform().userFunctions().queryCurrentUserProperty(PlatformUserFunctions::UserProperty::LoginName),
														   VeyonCore::platform().coreFunctions().activeDesktopName());
}



bool DesktopServicesFeaturePlugin::openWebsite(const QString& urlString)
{
	QUrl url(urlString, QUrl::TolerantMode);
	if (url.scheme().isEmpty())
	{
		url = QUrl(QStringLiteral("http://") + urlString, QUrl::TolerantMode);
	}

	if (url.isEmpty() || url.isValid() == false)
	{
		vWarning() << "empty or invalid URL";
		return false;
	}

	if (QDesktopServices::openUrl(url) == false)
	{
		vWarning() << "could not open URL" << url << "via QDesktopServices - trying native generic URL handler";

		runApplicationAsUser(QStringLiteral("%1 %2").arg(
			VeyonCore::platform().coreFunctions().genericUrlHandler(),
			url.toString()));
	}

	return true;
}



void DesktopServicesFeaturePlugin::updatePredefinedApplications()
{
	m_predefinedApps = m_configuration.predefinedApplications();

	auto master = VeyonCore::instance()->findChild<VeyonMasterInterface*>();
	if (master)
	{
		const auto userApps = DesktopServicesConfiguration(master->userConfigurationObject()).predefinedApplications();
		for (const auto& userApp : userApps)
		{
			m_predefinedApps.append(userApp);
		}
	}
}



void DesktopServicesFeaturePlugin::updatePredefinedWebsites()
{
	m_predefinedWebsites = m_configuration.predefinedWebsites();

	auto master = VeyonCore::instance()->findChild<VeyonMasterInterface*>();
	if (master)
	{
		const auto userWebsites = DesktopServicesConfiguration(master->userConfigurationObject()).predefinedWebsites();
		for (const auto& userWebsite : userWebsites)
		{
			m_predefinedWebsites.append(userWebsite);
		}
	}
}



void DesktopServicesFeaturePlugin::updatePredefinedApplicationFeatures()
{
	m_predefinedAppsFeatures.clear();

	updatePredefinedApplications();

	m_predefinedAppsFeatures.reserve(m_predefinedApps.size() + 1);

	for (const auto& app : std::as_const(m_predefinedApps))
	{
		const auto appObject = DesktopServiceObject(app.toObject());
		m_predefinedAppsFeatures.append(Feature(m_startAppFeature.name(), Feature::Flag::Action | Feature::Flag::Master,
												appObject.uid(), m_quickLaunchFeature.uid(),
												appObject.name(), {},
												tr("Start application \"%1\"").arg(appObject.path()),
												QStringLiteral(":/desktopservices/preferences-desktop-launch-feedback.png")));
	}

	auto primaryFeature = Feature(m_startAppFeature.name(),
								  Feature::Flag::Action | Feature::Flag::Master,
								  m_startAppFeature.uid(),
								  m_quickLaunchFeature.uid(),
								  tr("Run custom application..."), {},
								  tr("Start a custom application on selected computers."),
								  QStringLiteral(":/desktopservices/preferences-desktop-launch-feedback.png"));
	m_predefinedAppsFeatures.append(primaryFeature);
}



void DesktopServicesFeaturePlugin::updatePredefinedWebsiteFeatures()
{
	m_predefinedWebsitesFeatures.clear();

	updatePredefinedWebsites();

	m_predefinedWebsitesFeatures.reserve(m_predefinedWebsites.size() + 1);

	for (const auto& website : std::as_const(m_predefinedWebsites))
	{
		const auto websiteObject = DesktopServiceObject(website.toObject());
		m_predefinedWebsitesFeatures.append(Feature(m_openWebsiteFeature.name(), Feature::Flag::Action | Feature::Flag::Master,
													websiteObject.uid(), m_quickLaunchFeature.uid(),
													websiteObject.name(), {},
													tr("Open website \"%1\"").arg(websiteObject.path()),
													QStringLiteral(":/desktopservices/internet-web-browser.png")));
	}

	auto primaryFeature = Feature(m_openWebsiteFeature.name(),
								  Feature::Flag::Action | Feature::Flag::Master,
								  m_openWebsiteFeature.uid(),
								  m_quickLaunchFeature.uid(),
								  tr("Open custom website..."), {},
								  tr("Open a custom website on selected computers."),
								  QStringLiteral(":/desktopservices/internet-web-browser.png"));
	m_predefinedWebsitesFeatures.append(primaryFeature);
}



QString DesktopServicesFeaturePlugin::predefinedServicePath(Feature::Uid subFeatureUid) const
{
	for (const auto& services : {m_predefinedApps, m_predefinedWebsites})
	{
		for (const auto& service : services)
		{
			const auto serviceObject = DesktopServiceObject(service.toObject());
			if (serviceObject.uid() == subFeatureUid)
			{
				return serviceObject.path();
			}
		}
	}

	return {};
}


IMPLEMENT_CONFIG_PROXY(DesktopServicesConfiguration)
