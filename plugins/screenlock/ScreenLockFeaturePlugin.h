// SPDX-FileCopyrightText: 2017-2026 Tobias Junghans <tobydox@veyon.io>
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QAbstractNativeEventFilter>
#include <QTimer>

#include "CommandLineIO.h"
#include "CommandLinePluginInterface.h"
#include "FeatureProviderInterface.h"

class LockWidget;

class ScreenLockFeaturePlugin : public QObject,
								FeatureProviderInterface,
								PluginInterface,
								CommandLineIO,
								CommandLinePluginInterface,
								public QAbstractNativeEventFilter
{
	Q_OBJECT
	Q_PLUGIN_METADATA(IID "io.veyon.Veyon.Plugins.ScreenLock")
	Q_INTERFACES(PluginInterface FeatureProviderInterface CommandLinePluginInterface)
public:
	enum class FeatureCommand {
		StartLock,
		StopLock,
		SetBackground,
		ClearBackground
	};
	Q_ENUM(FeatureCommand)

	enum class Argument {
		BackgroundData
	};
	Q_ENUM(Argument)

	explicit ScreenLockFeaturePlugin(QObject* parent = nullptr);
	~ScreenLockFeaturePlugin() override;

	Plugin::Uid uid() const override
	{
		return Plugin::Uid{QStringLiteral("2ad98ccb-e9a5-43ef-8c4c-876ac5efbcb1")};
	}

	QVersionNumber version() const override
	{
		return QVersionNumber(1, 3);
	}

	QString name() const override
	{
		return QStringLiteral("ScreenLock");
	}

	QString description() const override
	{
		return tr("Lock screen and input devices of a computer");
	}

	QString vendor() const override
	{
		return QStringLiteral("Veyon Community");
	}

	QString copyright() const override
	{
		return QStringLiteral("Tobias Junghans");
	}

	QString commandLineModuleName() const override
	{
		return QStringLiteral("screenlock");
	}

	QString commandLineModuleHelp() const override
	{
		return tr("Commands for screen lock and emergency bypass password");
	}

	QStringList commands() const override
	{
		return m_commands.keys();
	}

	QString commandHelp(const QString& command) const override
	{
		return m_commands.value(command);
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

	bool handleFeatureMessage(VeyonWorkerInterface& worker, const FeatureMessage& message) override;

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
	bool nativeEventFilter(const QByteArray& eventType, void* message, qintptr* result) override;
#else
	bool nativeEventFilter(const QByteArray& eventType, void* message, long* result) override;
#endif

public Q_SLOTS:
	CommandLinePluginInterface::RunResult handle_help(const QStringList& arguments);
	CommandLinePluginInterface::RunResult handle_setbypasspassword(const QStringList& arguments);

private:
	static bool isStudentClientMachine();
	static QString masterBackgroundFilePath();
	static QString clientBackgroundFilePath();
	static QString bypassHashFilePath();
	static QByteArray loadFileBytes(const QString& path);
	static void saveClientBackground(const QByteArray& data);
	static void clearClientBackground();

	void checkAutoLockOnStartup();
	void registerRelockHotkey();
	void unregisterRelockHotkey();
	void showBackgroundConfigDialog(VeyonMasterInterface& master,
									const ComputerControlInterfaceList& computerControlInterfaces);

	const Feature m_screenLockFeature;
	const Feature m_lockNowSubFeature;
	const Feature m_configureBackgroundFeature;
	const Feature m_lockInputDevicesFeature;
	const FeatureList m_features;
	const QMap<QString, QString> m_commands;

	LockWidget* m_lockWidget;

	QTimer m_autoLockTimer;
	bool m_autoLockTriggered{false};
	bool m_unlockedByMaster{false};
	bool m_hotkeyRegistered{false};
};
