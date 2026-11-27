// SPDX-FileCopyrightText: 2026 Veyon Custom Contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>
#include <QStandardPaths>
#include <QtConcurrent>

#include "ComputerControlInterface.h"
#include "RemoteInstallDialog.h"
#include "RemoteUninstallDialog.h"
#include "SoftwareManagementPlugin.h"
#include "VeyonMasterInterface.h"
#include "VeyonServerInterface.h"
#include "WindowsSoftwareManager.h"


namespace
{
constexpr qint64 UploadChunkSize = 256 * 1024; // 256 KB per FeatureMessage chunk
}


SoftwareManagementPlugin::SoftwareManagementPlugin(QObject* parent) :
	QObject(parent),
	m_softwareMenuFeature(QStringLiteral("SoftwareManagement"),
						  Feature::Flag::Action | Feature::Flag::Master,
						  Feature::Uid("01c1f3d9-ae87-41ce-ad69-7f2b3c4d5e67"),
						  Feature::Uid(),
						  tr("Software"), {},
						  tr("Install or uninstall software remotely on client computers."),
						  QStringLiteral(":/filetransfer/distribute-files.png")),
	m_installSoftwareFeature(QStringLiteral("RemoteInstallSoftware"),
							 Feature::Flag::Action | Feature::Flag::AllComponents,
							 Feature::Uid("12d204ea-bf98-42df-be7a-803c4d5e6f78"),
							 m_softwareMenuFeature.uid(),
							 tr("Install software..."), {},
							 tr("Remotely install an MSI, EXE or Winget package on selected computers."),
							 QStringLiteral(":/filetransfer/distribute-files.png")),
	m_uninstallSoftwareFeature(QStringLiteral("RemoteUninstallSoftware"),
							   Feature::Flag::Action | Feature::Flag::AllComponents,
							   Feature::Uid("23e315fb-ca09-43e0-cf8b-914d5e6f7089"),
							   m_softwareMenuFeature.uid(),
							   tr("Uninstall software..."), {},
							   tr("View installed software on selected computers and uninstall remotely."),
							   QStringLiteral(":/core/document-edit.png")),
	m_features({m_softwareMenuFeature, m_installSoftwareFeature, m_uninstallSoftwareFeature})
{
}



bool SoftwareManagementPlugin::controlFeature(Feature::Uid featureUid, Operation operation,
											  const QVariantMap& arguments,
											  const ComputerControlInterfaceList& computerControlInterfaces)
{
	Q_UNUSED(arguments)

	if (hasFeature(featureUid) == false || operation != Operation::Start)
	{
		return false;
	}

	Q_UNUSED(computerControlInterfaces)
	return true;
}



bool SoftwareManagementPlugin::startFeature(VeyonMasterInterface& master, const Feature& feature,
											const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (feature == m_installSoftwareFeature)
	{
		if (m_installDialog)
		{
			m_installDialog->close();
			m_installDialog->deleteLater();
		}

		m_installDialog = new RemoteInstallDialog(*this, computerControlInterfaces, master.mainWindow());
		m_installDialog->setAttribute(Qt::WA_DeleteOnClose);
		m_installDialog->show();
		return true;
	}

	if (feature == m_uninstallSoftwareFeature)
	{
		if (m_uninstallDialog)
		{
			m_uninstallDialog->close();
			m_uninstallDialog->deleteLater();
		}

		m_uninstallDialog = new RemoteUninstallDialog(*this, computerControlInterfaces, master.mainWindow());
		m_uninstallDialog->setAttribute(Qt::WA_DeleteOnClose);
		m_uninstallDialog->show();
		return true;
	}

	return false;
}



bool SoftwareManagementPlugin::handleFeatureMessage(ComputerControlInterface::Pointer computerControlInterface,
													const FeatureMessage& message)
{
	if (message.featureUid() == m_installSoftwareFeature.uid() &&
		message.command<FeatureCommand>() == FeatureCommand::InstallResult)
	{
		if (m_installDialog)
		{
			const bool success = message.argument(Argument::Success).toBool();
			const int exitCode = message.argument(Argument::ExitCode).toInt();
			const QString details = message.argument(Argument::Message).toString();

			m_installDialog->updateComputerStatus(
				computerControlInterface,
				success ? tr("Installed") : tr("Failed (%1)").arg(exitCode),
				details);
		}
		return true;
	}

	if (message.featureUid() == m_uninstallSoftwareFeature.uid())
	{
		if (message.command<FeatureCommand>() == FeatureCommand::InstalledSoftwareList)
		{
			if (m_uninstallDialog)
			{
				const auto doc = QJsonDocument::fromJson(message.argument(Argument::SoftwareList).toByteArray());
				m_uninstallDialog->onSoftwareListReceived(computerControlInterface, doc.array());
			}
			return true;
		}

		if (message.command<FeatureCommand>() == FeatureCommand::UninstallResult)
		{
			if (m_uninstallDialog)
			{
				m_uninstallDialog->onUninstallResultReceived(
					computerControlInterface,
					message.argument(Argument::Success).toBool(),
					message.argument(Argument::ExitCode).toInt(),
					message.argument(Argument::Message).toString());
			}
			return true;
		}
	}

	return false;
}



bool SoftwareManagementPlugin::handleFeatureMessage(VeyonServerInterface& server,
													const MessageContext& messageContext,
													const FeatureMessage& message)
{
	if (message.featureUid() == m_installSoftwareFeature.uid())
	{
		const QString jobId = message.argument(Argument::JobId).toString();

		switch (message.command<FeatureCommand>())
		{
		case FeatureCommand::BeginFileUpload:
		{
			cleanupStaging(jobId);

			const QString fileName = QFileInfo(message.argument(Argument::FileName).toString()).fileName();
			const QString baseDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
									+ QStringLiteral("/Staging/") + jobId;
			QDir().mkpath(baseDir);

			StagedUpload upload;
			upload.dirPath = baseDir;
			upload.filePath = baseDir + QLatin1Char('/') + fileName;
			upload.expectedSha256 = message.argument(Argument::ExpectedSha256).toString();
			upload.file = new QFile(upload.filePath);

			if (!upload.file->open(QFile::WriteOnly | QFile::Truncate))
			{
				delete upload.file;
				FeatureMessage reply(m_installSoftwareFeature.uid(), FeatureCommand::InstallResult);
				reply.addArgument(Argument::JobId, jobId);
				reply.addArgument(Argument::Success, false);
				reply.addArgument(Argument::ExitCode, -1);
				reply.addArgument(Argument::Message, QStringLiteral("Failed to create staging file"));
				server.sendFeatureMessageReply(messageContext, reply);
				return true;
			}

			m_stagedUploads.insert(jobId, upload);
			return true;
		}

		case FeatureCommand::FileUploadChunk:
		{
			auto it = m_stagedUploads.find(jobId);
			if (it != m_stagedUploads.end() && it->file && it->file->isOpen())
			{
				it->file->write(message.argument(Argument::DataChunk).toByteArray());
			}
			return true;
		}

		case FeatureCommand::ExecuteInstall:
		{
			const bool useStagedFile = message.argument(Argument::UseStagedFile).toBool();
			const bool isWinget = message.argument(Argument::IsWinget).toBool();
			const QString silentArgs = message.argument(Argument::SilentArguments).toString();
			QString packageSource = message.argument(Argument::PackageSource).toString();
			QString expectedHash;

			if (useStagedFile)
			{
				auto it = m_stagedUploads.find(jobId);
				if (it == m_stagedUploads.end())
				{
					FeatureMessage reply(m_installSoftwareFeature.uid(), FeatureCommand::InstallResult);
					reply.addArgument(Argument::JobId, jobId);
					reply.addArgument(Argument::Success, false);
					reply.addArgument(Argument::ExitCode, -1);
					reply.addArgument(Argument::Message, QStringLiteral("Staged installer not found"));
					server.sendFeatureMessageReply(messageContext, reply);
					return true;
				}

				if (it->file)
				{
					it->file->flush();
					it->file->close();
					delete it->file;
					it->file = nullptr;
				}
				packageSource = it->filePath;
				expectedHash = it->expectedSha256;
			}

			const auto featureUid = m_installSoftwareFeature.uid();
			(void)QtConcurrent::run([this, &server, messageContext, featureUid, jobId,
									 packageSource, expectedHash, silentArgs, isWinget, useStagedFile]() {
				WindowsSoftwareManager::ExecutionResult res;

				if (useStagedFile && !expectedHash.isEmpty())
				{
					QFile f(packageSource);
					if (f.open(QFile::ReadOnly))
					{
						QCryptographicHash hash(QCryptographicHash::Sha256);
						hash.addData(&f);
						const QString actualHash = QString::fromLatin1(hash.result().toHex());
						if (actualHash.compare(expectedHash, Qt::CaseInsensitive) != 0)
						{
							res = {false, -3, QStringLiteral("SHA-256 checksum mismatch for uploaded installer")};
						}
					}
				}

				if (res.exitCode != -3)
				{
					res = WindowsSoftwareManager::installPackage(packageSource, silentArgs, isWinget);
				}

				QMetaObject::invokeMethod(this, [this, &server, messageContext, featureUid, jobId, useStagedFile, res]() {
					if (useStagedFile)
					{
						cleanupStaging(jobId);
					}

					FeatureMessage reply(featureUid, FeatureCommand::InstallResult);
					reply.addArgument(Argument::JobId, jobId);
					reply.addArgument(Argument::Success, res.success);
					reply.addArgument(Argument::ExitCode, res.exitCode);
					reply.addArgument(Argument::Message, res.message);
					server.sendFeatureMessageReply(messageContext, reply);
				}, Qt::QueuedConnection);
			});

			return true;
		}

		default:
			break;
		}
	}

	if (message.featureUid() == m_uninstallSoftwareFeature.uid())
	{
		switch (message.command<FeatureCommand>())
		{
		case FeatureCommand::QueryInstalledSoftware:
		{
			const auto featureUid = m_uninstallSoftwareFeature.uid();
			(void)QtConcurrent::run([this, &server, messageContext, featureUid]() {
				const auto list = WindowsSoftwareManager::enumerateInstalledSoftware();
				const auto payload = QJsonDocument(list).toJson(QJsonDocument::Compact);

				QMetaObject::invokeMethod(this, [&server, messageContext, featureUid, payload]() {
					FeatureMessage reply(featureUid, FeatureCommand::InstalledSoftwareList);
					reply.addArgument(Argument::SoftwareList, payload);
					server.sendFeatureMessageReply(messageContext, reply);
				}, Qt::QueuedConnection);
			});
			return true;
		}

		case FeatureCommand::ExecuteUninstall:
		{
			const QString jobId = message.argument(Argument::JobId).toString();
			const QString extraSilentArgs = message.argument(Argument::SilentArguments).toString();
			const auto doc = QJsonDocument::fromJson(message.argument(Argument::SoftwareEntryJson).toByteArray());
			const auto entry = SoftwareEntry::fromJson(doc.object());
			const auto featureUid = m_uninstallSoftwareFeature.uid();

			(void)QtConcurrent::run([this, &server, messageContext, featureUid, jobId, entry, extraSilentArgs]() {
				const auto res = WindowsSoftwareManager::uninstallPackage(entry, extraSilentArgs);

				QMetaObject::invokeMethod(this, [&server, messageContext, featureUid, jobId, res]() {
					FeatureMessage reply(featureUid, FeatureCommand::UninstallResult);
					reply.addArgument(Argument::JobId, jobId);
					reply.addArgument(Argument::Success, res.success);
					reply.addArgument(Argument::ExitCode, res.exitCode);
					reply.addArgument(Argument::Message, res.message);
					server.sendFeatureMessageReply(messageContext, reply);
				}, Qt::QueuedConnection);
			});
			return true;
		}

		default:
			break;
		}
	}

	return false;
}



void SoftwareManagementPlugin::startRemoteInstallFromFile(const QString& jobId,
														  const QString& localFilePath,
														  const QString& silentArgs,
														  const ComputerControlInterfaceList& targets)
{
	QFile file(localFilePath);
	if (!file.open(QFile::ReadOnly))
	{
		for (const auto& target : targets)
		{
			if (m_installDialog)
			{
				m_installDialog->updateComputerStatus(target, tr("Error"), tr("Cannot open local file"));
			}
		}
		return;
	}

	// Compute SHA-256 for integrity verification
	QCryptographicHash hash(QCryptographicHash::Sha256);
	hash.addData(&file);
	const QString sha256 = QString::fromLatin1(hash.result().toHex());
	file.seek(0);

	// 1. Begin upload
	sendFeatureMessage(FeatureMessage(m_installSoftwareFeature.uid(), FeatureCommand::BeginFileUpload)
						   .addArgument(Argument::JobId, jobId)
						   .addArgument(Argument::FileName, QFileInfo(localFilePath).fileName())
						   .addArgument(Argument::ExpectedSha256, sha256),
					   targets);

	// 2. Send chunks
	while (!file.atEnd())
	{
		const QByteArray chunk = file.read(UploadChunkSize);
		sendFeatureMessage(FeatureMessage(m_installSoftwareFeature.uid(), FeatureCommand::FileUploadChunk)
							   .addArgument(Argument::JobId, jobId)
							   .addArgument(Argument::DataChunk, chunk),
						   targets);
	}

	for (const auto& target : targets)
	{
		if (m_installDialog)
		{
			m_installDialog->updateComputerStatus(target, tr("Installing..."));
		}
	}

	// 3. Execute installation
	sendFeatureMessage(FeatureMessage(m_installSoftwareFeature.uid(), FeatureCommand::ExecuteInstall)
						   .addArgument(Argument::JobId, jobId)
						   .addArgument(Argument::UseStagedFile, true)
						   .addArgument(Argument::IsWinget, false)
						   .addArgument(Argument::SilentArguments, silentArgs),
					   targets);
}



void SoftwareManagementPlugin::startRemoteInstallFromSource(const QString& jobId,
															const QString& packageSource,
															const QString& silentArgs,
															bool isWinget,
															const ComputerControlInterfaceList& targets)
{
	sendFeatureMessage(FeatureMessage(m_installSoftwareFeature.uid(), FeatureCommand::ExecuteInstall)
						   .addArgument(Argument::JobId, jobId)
						   .addArgument(Argument::UseStagedFile, false)
						   .addArgument(Argument::PackageSource, packageSource)
						   .addArgument(Argument::SilentArguments, silentArgs)
						   .addArgument(Argument::IsWinget, isWinget),
					   targets);
}



void SoftwareManagementPlugin::requestInstalledSoftwareList(const ComputerControlInterfaceList& targets)
{
	sendFeatureMessage(FeatureMessage(m_uninstallSoftwareFeature.uid(), FeatureCommand::QueryInstalledSoftware),
					   targets);
}



void SoftwareManagementPlugin::startRemoteUninstall(const QString& jobId,
													const SoftwareEntry& entry,
													const QString& extraSilentArgs,
													const ComputerControlInterfaceList& targets)
{
	const auto entryJson = QJsonDocument(entry.toJson()).toJson(QJsonDocument::Compact);

	sendFeatureMessage(FeatureMessage(m_uninstallSoftwareFeature.uid(), FeatureCommand::ExecuteUninstall)
						   .addArgument(Argument::JobId, jobId)
						   .addArgument(Argument::SoftwareEntryJson, entryJson)
						   .addArgument(Argument::SilentArguments, extraSilentArgs),
					   targets);
}



void SoftwareManagementPlugin::cleanupStaging(const QString& jobId)
{
	auto it = m_stagedUploads.find(jobId);
	if (it != m_stagedUploads.end())
	{
		if (it->file)
		{
			it->file->close();
			delete it->file;
		}
		if (!it->dirPath.isEmpty())
		{
			QDir(it->dirPath).removeRecursively();
		}
		m_stagedUploads.erase(it);
	}
}
