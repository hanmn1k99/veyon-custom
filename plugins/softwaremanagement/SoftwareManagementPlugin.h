// SPDX-FileCopyrightText: 2026 Veyon Custom Contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QFile>
#include <QHash>
#include <QPointer>

#include "FeatureProviderInterface.h"
#include "SoftwareEntry.h"

class RemoteInstallDialog;
class RemoteUninstallDialog;

class SoftwareManagementPlugin : public QObject, FeatureProviderInterface, PluginInterface
{
	Q_OBJECT
	Q_PLUGIN_METADATA(IID "io.veyon.Veyon.Plugins.SoftwareManagement")
	Q_INTERFACES(PluginInterface FeatureProviderInterface)
public:
	enum class FeatureCommand {
		// Remote Install
		BeginFileUpload,
		FileUploadChunk,
		ExecuteInstall,
		InstallResult,

		// Remote Uninstall
		QueryInstalledSoftware,
		InstalledSoftwareList,
		ExecuteUninstall,
		UninstallResult
	};
	Q_ENUM(FeatureCommand)

	enum class Argument {
		JobId,
		FileName,
		DataChunk,
		ExpectedSha256,
		PackageSource,
		SilentArguments,
		IsWinget,
		UseStagedFile,
		SoftwareList,
		SoftwareEntryJson,
		Success,
		ExitCode,
		Message
	};
	Q_ENUM(Argument)

	explicit SoftwareManagementPlugin(QObject* parent = nullptr);
	~SoftwareManagementPlugin() override = default;

	Plugin::Uid uid() const override
	{
		return Plugin::Uid{QStringLiteral("f5b0e2c8-9d76-40bd-9c58-6e1a2b3c4d56")};
	}

	QVersionNumber version() const override
	{
		return QVersionNumber(1, 0);
	}

	QString name() const override
	{
		return QStringLiteral("SoftwareManagement");
	}

	QString description() const override
	{
		return tr("Remotely install and uninstall software on client computers");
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

	bool handleFeatureMessage(ComputerControlInterface::Pointer computerControlInterface,
							  const FeatureMessage& message) override;

	bool handleFeatureMessage(VeyonServerInterface& server,
							  const MessageContext& messageContext,
							  const FeatureMessage& message) override;

	// Master-side helper methods invoked by dialogs
	void startRemoteInstallFromFile(const QString& jobId,
									const QString& localFilePath,
									const QString& silentArgs,
									const ComputerControlInterfaceList& targets);

	void startRemoteInstallFromSource(const QString& jobId,
									  const QString& packageSource,
									  const QString& silentArgs,
									  bool isWinget,
									  const ComputerControlInterfaceList& targets);

	void requestInstalledSoftwareList(const ComputerControlInterfaceList& targets);

	void startRemoteUninstall(const QString& jobId,
							  const SoftwareEntry& entry,
							  const QString& extraSilentArgs,
							  const ComputerControlInterfaceList& targets);

private:
	struct StagedUpload
	{
		QString dirPath;
		QString filePath;
		QString expectedSha256;
		QFile* file{nullptr};
	};

	void cleanupStaging(const QString& jobId);

	const Feature m_softwareMenuFeature;
	const Feature m_installSoftwareFeature;
	const Feature m_uninstallSoftwareFeature;
	const FeatureList m_features;

	QPointer<RemoteInstallDialog> m_installDialog;
	QPointer<RemoteUninstallDialog> m_uninstallDialog;

	QHash<QString, StagedUpload> m_stagedUploads;
};
