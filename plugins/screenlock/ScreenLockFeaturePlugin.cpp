// SPDX-FileCopyrightText: 2017-2026 Tobias Junghans <tobydox@veyon.io>
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QBuffer>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QImage>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QStandardPaths>
#include <QVBoxLayout>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

#include "ComputerControlInterface.h"
#include "FeatureWorkerManager.h"
#include "LockWidget.h"
#include "PlatformCoreFunctions.h"
#include "PlatformInputDeviceFunctions.h"
#include "PlatformSessionFunctions.h"
#include "ScreenLockFeaturePlugin.h"
#include "VeyonMasterInterface.h"
#include "VeyonServerInterface.h"


namespace
{
constexpr int RelockHotkeyId = 0x5659; // 'VY'
}


ScreenLockFeaturePlugin::ScreenLockFeaturePlugin(QObject* parent) :
	QObject(parent),
	m_screenLockFeature(QStringLiteral("ScreenLock"),
						Feature::Flag::Mode | Feature::Flag::AllComponents,
						Feature::Uid("ccb535a2-1d24-4cc1-a709-8b47d2b2ac79"),
						Feature::Uid(),
						tr("Lock"), tr("Unlock"),
						tr("To reclaim all user's full attention you can lock "
						   "their computers using this button. "
						   "In this mode all input devices are locked and "
						   "the screens are blacked."),
						QStringLiteral(":/screenlock/system-lock-screen.png")),
	m_lockNowSubFeature(QStringLiteral("ScreenLockNow"),
						Feature::Flag::Action | Feature::Flag::Master,
						Feature::Uid("c1a2b3d4-5e6f-47a8-9b0c-1d2e3f4a5b6c"),
						m_screenLockFeature.uid(),
						tr("Lock screen"), {},
						tr("Lock selected student computers immediately."),
						QStringLiteral(":/screenlock/system-lock-screen.png")),
	m_configureBackgroundFeature(QStringLiteral("ScreenLockBackground"),
								 Feature::Flag::Action | Feature::Flag::Master,
								 Feature::Uid("d2b3c4e5-6f7a-48b9-ac1d-2e3f4a5b6c7d"),
								 m_screenLockFeature.uid(),
								 tr("Customize lock background..."), {},
								 tr("Choose a custom background image behind the padlock icon on student computers."),
								 QStringLiteral(":/core/document-edit.png")),
	m_lockInputDevicesFeature(QStringLiteral("InputDevicesLock"),
							  Feature::Flag::Mode | Feature::Flag::AllComponents | Feature::Flag::Meta,
							  Feature::Uid("e4a77879-e544-4fec-bc18-e534f33b934c"),
							  {},
							  tr("Lock input devices"), tr("Unlock input devices"),
							  tr("To reclaim all user's full attention you can lock "
								 "their computers using this button. "
								 "In this mode all input devices are locked while the desktop is still visible."),
							  QStringLiteral(":/screenlock/system-lock-screen.png")),
	m_features({m_screenLockFeature, m_lockNowSubFeature, m_configureBackgroundFeature, m_lockInputDevicesFeature}),
	m_commands({
		{QStringLiteral("help"), tr("Show help about command")},
		{QStringLiteral("setbypasspassword"), tr("Set emergency bypass password for Ctrl+Shift+/")}
	}),
	m_lockWidget(nullptr)
{
	if (VeyonCore::component() == VeyonCore::Component::Service)
	{
		connect(VeyonCore::instance(), &VeyonCore::initialized,
				this, []() {
			VeyonCore::platform().inputDeviceFunctions().enableInputDevices();
		});
	}

	if (VeyonCore::component() == VeyonCore::Component::Server)
	{
		connect(VeyonCore::instance(), &VeyonCore::initialized,
				this, [this]() {
			registerRelockHotkey();
			if (isStudentClientMachine())
			{
				m_autoLockTimer.setInterval(3000);
				connect(&m_autoLockTimer, &QTimer::timeout, this, &ScreenLockFeaturePlugin::checkAutoLockOnStartup);
				m_autoLockTimer.start();
			}
		});
	}
}



ScreenLockFeaturePlugin::~ScreenLockFeaturePlugin()
{
	unregisterRelockHotkey();
	delete m_lockWidget;
}



bool ScreenLockFeaturePlugin::isStudentClientMachine()
{
	// Teacher's Master PC has veyon-master.exe installed; student machines (/NoMaster) do not.
	const QString masterExe = QCoreApplication::applicationDirPath() + QStringLiteral("/veyon-master.exe");
	if (QFileInfo::exists(masterExe))
	{
		return false;
	}

#ifdef Q_OS_WIN
	const QString overridePath = qEnvironmentVariable("ProgramData", QStringLiteral("C:\\ProgramData"))
								 + QStringLiteral("\\Veyon\\disable-autolock");
	if (QFileInfo::exists(overridePath))
	{
		return false;
	}
#endif

	return true;
}



QString ScreenLockFeaturePlugin::masterBackgroundFilePath()
{
	const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
	QDir().mkpath(dir);
	return dir + QStringLiteral("/lock-background.jpg");
}



QString ScreenLockFeaturePlugin::clientBackgroundFilePath()
{
#ifdef Q_OS_WIN
	const QString dir = qEnvironmentVariable("ProgramData", QStringLiteral("C:\\ProgramData"))
						+ QStringLiteral("\\Veyon");
	QDir().mkpath(dir);
	return dir + QStringLiteral("\\lock-background.jpg");
#else
	const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
	QDir().mkpath(dir);
	return dir + QStringLiteral("/lock-background.jpg");
#endif
}



QString ScreenLockFeaturePlugin::bypassHashFilePath()
{
#ifdef Q_OS_WIN
	const QString dir = qEnvironmentVariable("ProgramData", QStringLiteral("C:\\ProgramData"))
						+ QStringLiteral("\\Veyon");
	QDir().mkpath(dir);
	return dir + QStringLiteral("\\lock-bypass.hash");
#else
	const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
	QDir().mkpath(dir);
	return dir + QStringLiteral("/lock-bypass.hash");
#endif
}



QByteArray ScreenLockFeaturePlugin::loadFileBytes(const QString& path)
{
	QFile f(path);
	if (f.open(QFile::ReadOnly))
	{
		return f.readAll();
	}
	return {};
}



void ScreenLockFeaturePlugin::saveClientBackground(const QByteArray& data)
{
	if (data.isEmpty())
	{
		return;
	}

	QFile f(clientBackgroundFilePath());
	if (f.open(QFile::WriteOnly | QFile::Truncate))
	{
		f.write(data);
	}
}



void ScreenLockFeaturePlugin::clearClientBackground()
{
	QFile::remove(clientBackgroundFilePath());
}



void ScreenLockFeaturePlugin::registerRelockHotkey()
{
#ifdef Q_OS_WIN
	if (m_hotkeyRegistered)
	{
		return;
	}

	if (auto* app = QCoreApplication::instance())
	{
		app->installNativeEventFilter(this);
		if (RegisterHotKey(nullptr, RelockHotkeyId, MOD_CONTROL | MOD_SHIFT | MOD_NOREPEAT, VK_OEM_2))
		{
			m_hotkeyRegistered = true;
			vInfo() << "ScreenLock: registered global Ctrl+Shift+/ re-lock hotkey";
		}
	}
#endif
}



void ScreenLockFeaturePlugin::unregisterRelockHotkey()
{
#ifdef Q_OS_WIN
	if (m_hotkeyRegistered)
	{
		UnregisterHotKey(nullptr, RelockHotkeyId);
		if (auto* app = QCoreApplication::instance())
		{
			app->removeNativeEventFilter(this);
		}
		m_hotkeyRegistered = false;
	}
#endif
}



#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
bool ScreenLockFeaturePlugin::nativeEventFilter(const QByteArray& eventType, void* message, qintptr* result)
#else
bool ScreenLockFeaturePlugin::nativeEventFilter(const QByteArray& eventType, void* message, long* result)
#endif
{
	Q_UNUSED(eventType)
	Q_UNUSED(result)

#ifdef Q_OS_WIN
	const auto* msg = static_cast<MSG*>(message);
	if (msg && msg->message == WM_HOTKEY && msg->wParam == RelockHotkeyId)
	{
		auto* server = VeyonCore::instance()->findChild<VeyonServerInterface*>();
		if (server && !server->featureWorkerManager().isWorkerRunning(m_screenLockFeature.uid()))
		{
			vInfo() << "ScreenLock: Ctrl+Shift+/ pressed while unlocked -> locking screen";
			m_unlockedByMaster = false;
			server->featureWorkerManager().sendMessageToManagedSystemWorker(
				FeatureMessage{m_screenLockFeature.uid(), FeatureCommand::StartLock});
		}
		return true;
	}
#else
	Q_UNUSED(message)
#endif

	return false;
}



CommandLinePluginInterface::RunResult ScreenLockFeaturePlugin::handle_help(const QStringList& arguments)
{
	Q_UNUSED(arguments)
	CommandLineIO::printUsage(QStringLiteral("screenlock"), QStringLiteral("setbypasspassword"),
							  {{QStringLiteral("PASSWORD"), tr("Emergency bypass password")}});
	return NoResult;
}



CommandLinePluginInterface::RunResult ScreenLockFeaturePlugin::handle_setbypasspassword(const QStringList& arguments)
{
	const QString password = arguments.value(0);
	if (password.isEmpty())
	{
		QFile::remove(bypassHashFilePath());
		CommandLineIO::info(tr("Emergency bypass password cleared."));
		return Successful;
	}

	const QByteArray salted = QByteArrayLiteral("veyon-custom-bypass:") + password.toUtf8();
	const QByteArray hexHash = QCryptographicHash::hash(salted, QCryptographicHash::Sha256).toHex();

	QFile f(bypassHashFilePath());
	if (!f.open(QFile::WriteOnly | QFile::Truncate))
	{
		CommandLineIO::error(tr("Failed to write bypass password hash file."));
		return Failed;
	}
	f.write(hexHash);
	f.close();

	CommandLineIO::info(tr("Emergency bypass password saved successfully."));
	return Successful;
}



void ScreenLockFeaturePlugin::checkAutoLockOnStartup()
{
	auto* server = VeyonCore::instance()->findChild<VeyonServerInterface*>();
	if (!server)
	{
		return;
	}

	const bool hasUser = VeyonCore::platform().sessionFunctions().currentSessionHasUser();
	if (!hasUser)
	{
		m_autoLockTriggered = false;
		m_unlockedByMaster = false;
		return;
	}

	if (!m_autoLockTriggered && !m_unlockedByMaster)
	{
		m_autoLockTriggered = true;
		vInfo() << "ScreenLock: auto-locking student computer on session startup";
		server->featureWorkerManager().sendMessageToManagedSystemWorker(
			FeatureMessage{m_screenLockFeature.uid(), FeatureCommand::StartLock});
	}
}



bool ScreenLockFeaturePlugin::controlFeature(Feature::Uid featureUid, Operation operation,
											 const QVariantMap& arguments,
											 const ComputerControlInterfaceList& computerControlInterfaces)
{
	Q_UNUSED(arguments)

	if (hasFeature(featureUid) == false)
	{
		return false;
	}

	const auto effectiveUid = (featureUid == m_lockNowSubFeature.uid())
								  ? m_screenLockFeature.uid()
								  : featureUid;

	if (operation == Operation::Start)
	{
		auto lockControlInterfaces = computerControlInterfaces;
		lockControlInterfaces.removeLocalHostInterfaces();

		FeatureMessage msg{effectiveUid, FeatureCommand::StartLock};
		if (effectiveUid == m_screenLockFeature.uid())
		{
			const QByteArray bgData = loadFileBytes(masterBackgroundFilePath());
			if (!bgData.isEmpty())
			{
				msg.addArgument(Argument::BackgroundData, bgData);
			}
		}

		sendFeatureMessage(msg, lockControlInterfaces);
		return true;
	}

	if (operation == Operation::Stop)
	{
		sendFeatureMessage(FeatureMessage{effectiveUid, FeatureCommand::StopLock}, computerControlInterfaces);
		return true;
	}

	return false;
}



bool ScreenLockFeaturePlugin::startFeature(VeyonMasterInterface& master, const Feature& feature,
										   const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (feature == m_configureBackgroundFeature)
	{
		showBackgroundConfigDialog(master, computerControlInterfaces);
		return true;
	}

	return controlFeature(feature.uid(), Operation::Start, {}, computerControlInterfaces);
}



void ScreenLockFeaturePlugin::showBackgroundConfigDialog(VeyonMasterInterface& master,
														 const ComputerControlInterfaceList& computerControlInterfaces)
{
	QDialog dialog(master.mainWindow());
	dialog.setWindowTitle(tr("Customize Lock Screen Background"));
	dialog.resize(480, 360);

	auto* layout = new QVBoxLayout(&dialog);

	auto* hint = new QLabel(
		tr("Choose a background image to display behind the padlock icon on student computers. "
		   "This setting is managed on the Master computer and synced to student computers."),
		&dialog);
	hint->setWordWrap(true);
	layout->addWidget(hint);

	auto* previewLabel = new QLabel(&dialog);
	previewLabel->setFixedSize(440, 220);
	previewLabel->setAlignment(Qt::AlignCenter);
	previewLabel->setStyleSheet(QStringLiteral("border: 1px solid #555; border-radius: 6px;"));
	layout->addWidget(previewLabel, 0, Qt::AlignCenter);

	QByteArray pendingBytes = loadFileBytes(masterBackgroundFilePath());
	bool hasCustom = !pendingBytes.isEmpty();

	auto renderPreview = [&]() {
		QPixmap canvas(previewLabel->size());
		QPainter p(&canvas);
		if (hasCustom && !pendingBytes.isEmpty())
		{
			QPixmap wp;
			wp.loadFromData(pendingBytes);
			if (!wp.isNull())
			{
				const QPixmap scaled = wp.scaled(canvas.size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
				p.drawPixmap((canvas.width() - scaled.width()) / 2,
							 (canvas.height() - scaled.height()) / 2,
							 scaled);
			}
			else
			{
				canvas.fill(QColor(64, 64, 64));
			}
		}
		else
		{
			canvas.fill(QColor(64, 64, 64));
		}

		QPixmap padlock(QStringLiteral(":/screenlock/locked-screen-background.png"));
		if (!padlock.isNull())
		{
			const QPixmap scaledPadlock = padlock.scaled(96, 96, Qt::KeepAspectRatio, Qt::SmoothTransformation);
			p.drawPixmap((canvas.width() - scaledPadlock.width()) / 2,
						 (canvas.height() - scaledPadlock.height()) / 2,
						 scaledPadlock);
		}
		previewLabel->setPixmap(canvas);
	};

	auto* btnRow = new QHBoxLayout();
	auto* chooseBtn = new QPushButton(tr("Choose Image..."), &dialog);
	auto* resetBtn = new QPushButton(tr("Reset to Default Gray"), &dialog);
	btnRow->addWidget(chooseBtn);
	btnRow->addWidget(resetBtn);
	btnRow->addStretch();
	layout->addLayout(btnRow);

	auto* bottomRow = new QHBoxLayout();
	auto* applyBtn = new QPushButton(tr("Save & Apply to Students"), &dialog);
	auto* cancelBtn = new QPushButton(tr("Cancel"), &dialog);
	bottomRow->addStretch();
	bottomRow->addWidget(applyBtn);
	bottomRow->addWidget(cancelBtn);
	layout->addLayout(bottomRow);

	connect(chooseBtn, &QPushButton::clicked, &dialog, [&]() {
		const QString path = QFileDialog::getOpenFileName(
			&dialog,
			tr("Select Lock Screen Background Image"),
			{},
			tr("Images (*.png *.jpg *.jpeg *.bmp)"));
		if (path.isEmpty())
		{
			return;
		}

		QImage img(path);
		if (img.isNull())
		{
			QMessageBox::warning(&dialog, dialog.windowTitle(), tr("Could not load selected image."));
			return;
		}

		if (img.width() > 1920 || img.height() > 1080)
		{
			img = img.scaled(1920, 1080, Qt::KeepAspectRatio, Qt::SmoothTransformation);
		}

		QByteArray encoded;
		QBuffer buf(&encoded);
		buf.open(QIODevice::WriteOnly);
		img.save(&buf, "JPG", 85);

		pendingBytes = encoded;
		hasCustom = true;
		renderPreview();
	});

	connect(resetBtn, &QPushButton::clicked, &dialog, [&]() {
		pendingBytes.clear();
		hasCustom = false;
		renderPreview();
	});

	connect(applyBtn, &QPushButton::clicked, &dialog, [&]() {
		auto targets = computerControlInterfaces;
		targets.removeLocalHostInterfaces();

		if (hasCustom && !pendingBytes.isEmpty())
		{
			QFile f(masterBackgroundFilePath());
			if (f.open(QFile::WriteOnly | QFile::Truncate))
			{
				f.write(pendingBytes);
			}
			sendFeatureMessage(FeatureMessage{m_screenLockFeature.uid(), FeatureCommand::SetBackground}
								   .addArgument(Argument::BackgroundData, pendingBytes),
							   targets);
		}
		else
		{
			QFile::remove(masterBackgroundFilePath());
			sendFeatureMessage(FeatureMessage{m_screenLockFeature.uid(), FeatureCommand::ClearBackground},
							   targets);
		}

		QMessageBox::information(&dialog, dialog.windowTitle(),
								 tr("Lock screen background saved and synced to %1 student computer(s).")
									 .arg(targets.size()));
		dialog.accept();
	});

	connect(cancelBtn, &QPushButton::clicked, &dialog, &QDialog::reject);

	renderPreview();
	dialog.exec();
}



bool ScreenLockFeaturePlugin::handleFeatureMessage(VeyonServerInterface& server,
												   const MessageContext& messageContext,
												   const FeatureMessage& message)
{
	Q_UNUSED(messageContext)

	if (message.featureUid() == m_screenLockFeature.uid() ||
		message.featureUid() == m_lockInputDevicesFeature.uid())
	{
		const auto cmd = message.command<FeatureCommand>();

		if (cmd == FeatureCommand::SetBackground)
		{
			saveClientBackground(message.argument(Argument::BackgroundData).toByteArray());
			return true;
		}

		if (cmd == FeatureCommand::ClearBackground)
		{
			clearClientBackground();
			return true;
		}

		if (cmd == FeatureCommand::StopLock)
		{
			m_unlockedByMaster = true;
			if (server.featureWorkerManager().isWorkerRunning(message.featureUid()))
			{
				server.featureWorkerManager().sendMessageToManagedSystemWorker(message);
			}
			return true;
		}

		if (cmd == FeatureCommand::StartLock)
		{
			m_unlockedByMaster = false;
			if (message.hasArgument(Argument::BackgroundData))
			{
				saveClientBackground(message.argument(Argument::BackgroundData).toByteArray());
			}
		}

		if (VeyonCore::platform().sessionFunctions().currentSessionHasUser() == false)
		{
			vDebug() << "not locking screen since not running in a user session";
			return true;
		}

		server.featureWorkerManager().sendMessageToManagedSystemWorker(message);

		return true;
	}

	return false;
}



bool ScreenLockFeaturePlugin::handleFeatureMessage(VeyonWorkerInterface& worker, const FeatureMessage& message)
{
	Q_UNUSED(worker);

	if (message.featureUid() == m_screenLockFeature.uid() ||
		message.featureUid() == m_lockInputDevicesFeature.uid())
	{
		switch (message.command<FeatureCommand>())
		{
		case FeatureCommand::StartLock:
			if (m_lockWidget == nullptr)
			{
				VeyonCore::platform().coreFunctions().disableScreenSaver();

				auto mode = LockWidget::BackgroundPixmap;
				QPixmap customWallpaper;
				if (message.featureUid() == m_lockInputDevicesFeature.uid())
				{
					mode = LockWidget::DesktopVisible;
				}
				else
				{
					const QString bgPath = clientBackgroundFilePath();
					if (QFileInfo::exists(bgPath))
					{
						customWallpaper.load(bgPath);
					}
				}

				m_lockWidget = new LockWidget(mode,
											  QPixmap(QStringLiteral(":/screenlock/locked-screen-background.png")),
											  customWallpaper);

				connect(m_lockWidget, &LockWidget::bypassAccepted, this, [this]() {
					delete m_lockWidget;
					m_lockWidget = nullptr;
					VeyonCore::platform().coreFunctions().restoreScreenSaverSettings();
					QCoreApplication::quit();
				});
			}
			return true;

		case FeatureCommand::StopLock:
			delete m_lockWidget;
			m_lockWidget = nullptr;

			VeyonCore::platform().coreFunctions().restoreScreenSaverSettings();

			QCoreApplication::quit();

			return true;

		default:
			break;
		}
	}

	return false;
}
