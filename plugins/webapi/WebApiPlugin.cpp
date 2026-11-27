// SPDX-FileCopyrightText: 2020-2026 Tobias Junghans <tobydox@veyon.io>
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QDialog>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QNetworkInterface>
#include <QPushButton>
#include <QStandardPaths>
#include <QUrl>
#include <QVBoxLayout>

#include "CommandLineIO.h"
#include "Filesystem.h"
#include "VeyonMasterInterface.h"
#include "WebApiConfigurationPage.h"
#include "WebApiHttpServer.h"
#include "WebApiPlugin.h"


WebApiPlugin::WebApiPlugin(QObject* parent) :
	QObject(parent),
	m_configuration(&VeyonCore::config()),
	m_httpServerThread(this),
	m_mobileControlFeature(QStringLiteral("WebApiMobileControl"),
						   Feature::Flag::Action | Feature::Flag::Master,
						   Feature::Uid("f9a8b7c6-5d4e-4f3a-8b2c-1d0e9f8a7b6c"),
						   Feature::Uid(),
						   tr("Mobile / WebAPI"), {},
						   tr("Show Mobile / WebAPI server status, connection links for Android/iOS and SSL certificate."),
						   QStringLiteral(":/webapi/webapi.png")),
	m_features({m_mobileControlFeature}),
	m_commands({
		{QStringLiteral("help"), tr("Show help about command")},
		{QStringLiteral("runserver"), tr("Run WebAPI server")}
	})
{
	if ((VeyonCore::component() == VeyonCore::Component::Service &&
		 m_configuration.httpServerEnabled()) ||
		VeyonCore::component() == VeyonCore::Component::Master)
	{
		connect(VeyonCore::instance(), &VeyonCore::initialized,
				this, &WebApiPlugin::startHttpServerThread);
	}
}



WebApiPlugin::~WebApiPlugin()
{
	stopHttpServerThread();
}



ConfigurationPage* WebApiPlugin::createConfigurationPage()
{
	return new WebApiConfigurationPage(m_configuration);
}



bool WebApiPlugin::controlFeature(Feature::Uid featureUid, Operation operation,
								  const QVariantMap& arguments,
								  const ComputerControlInterfaceList& computerControlInterfaces)
{
	Q_UNUSED(arguments)
	Q_UNUSED(computerControlInterfaces)

	return hasFeature(featureUid) && operation == Operation::Start;
}



bool WebApiPlugin::startFeature(VeyonMasterInterface& master, const Feature& feature,
								const ComputerControlInterfaceList& computerControlInterfaces)
{
	Q_UNUSED(computerControlInterfaces)

	if (feature == m_mobileControlFeature)
	{
		showMobileControlDialog(master.mainWindow());
		return true;
	}

	return false;
}



CommandLinePluginInterface::RunResult WebApiPlugin::handle_help(const QStringList& arguments)
{
	const auto command = arguments.value(0);

	if (command.isEmpty() || command == QLatin1String("runserver"))
	{
		CommandLineIO::printUsage(QStringLiteral("webapi"), QStringLiteral("runserver"), {});
		CommandLineIO::printDescription(tr("Runs the WebAPI server in the foreground with the configured settings "
										   "until the program is terminated."));
		return NoResult;
	}

	return InvalidCommand;
}



CommandLinePluginInterface::RunResult WebApiPlugin::handle_runserver(const QStringList& arguments)
{
	Q_UNUSED(arguments)

	m_httpServer = new WebApiHttpServer{m_configuration};

	if (m_httpServer->start() == false)
	{
		CommandLineIO::error(tr("Failed to start WebAPI server at port %1").arg(m_configuration.httpServerPort()));

		return Failed;
	}

	CommandLineIO::info(tr("WebAPI server running at port %1").arg(m_configuration.httpServerPort()));

	return VeyonCore::instance()->exec() == 0 ? Successful : Failed;
}



void WebApiPlugin::startHttpServerThread()
{
	if (m_httpServerThread.isRunning())
	{
		return;
	}

	m_httpServer = new WebApiHttpServer{m_configuration};
	m_httpServer->moveToThread(&m_httpServerThread);

	connect(&m_httpServerThread, &QThread::started, m_httpServer, &WebApiHttpServer::start);
	connect(&m_httpServerThread, &QThread::finished, m_httpServer, &QObject::deleteLater);

	m_httpServerThread.start();
}



void WebApiPlugin::stopHttpServerThread()
{
	if (m_httpServerThread.isRunning())
	{
		m_httpServerThread.quit();
		m_httpServerThread.wait(ServerThreadTerminationTimeout);
		m_httpServer = nullptr;
	}
}



void WebApiPlugin::showMobileControlDialog(QWidget* parent)
{
	QDialog dialog(parent);
	dialog.setWindowTitle(tr("Mobile / WebAPI Server"));
	dialog.resize(520, 360);

	auto* layout = new QVBoxLayout(&dialog);

	const QString scheme = m_configuration.httpsEnabled() ? QStringLiteral("https") : QStringLiteral("http");
	const int port = m_configuration.httpServerPort();

	auto* statusLabel = new QLabel(&dialog);
	auto* toggleBtn = new QPushButton(&dialog);

	auto updateStatusUi = [&]() {
		const bool running = m_httpServerThread.isRunning();
		statusLabel->setText(running
								 ? tr("<b>Status:</b> <span style='color:#10b981'>Running</span> (%1, port %2)")
									   .arg(scheme.toUpper())
									   .arg(port)
								 : tr("<b>Status:</b> <span style='color:#ef4444'>Stopped</span>"));
		toggleBtn->setText(running ? tr("Stop Server") : tr("Start Server"));
	};

	auto* topRow = new QHBoxLayout();
	topRow->addWidget(statusLabel, 1);
	topRow->addWidget(toggleBtn);
	layout->addLayout(topRow);

	auto* hintLabel = new QLabel(
		tr("Open one of the addresses below in Chrome on your Android phone (same Wi-Fi/LAN) to control this classroom:"),
		&dialog);
	hintLabel->setWordWrap(true);
	layout->addWidget(hintLabel);

	auto* urlList = new QListWidget(&dialog);
	const auto addresses = QNetworkInterface::allAddresses();
	for (const auto& addr : addresses)
	{
		if (addr.protocol() == QAbstractSocket::IPv4Protocol && !addr.isLoopback())
		{
			urlList->addItem(QStringLiteral("%1://%2:%3/").arg(scheme, addr.toString()).arg(port));
		}
	}
	if (urlList->count() == 0)
	{
		urlList->addItem(QStringLiteral("%1://127.0.0.1:%2/").arg(scheme).arg(port));
	}
	urlList->setCurrentRow(0);
	layout->addWidget(urlList, 1);

	auto* actionRow = new QHBoxLayout();
	auto* copyBtn = new QPushButton(tr("Copy URL"), &dialog);
	auto* openBtn = new QPushButton(tr("Open in Browser"), &dialog);
	auto* exportCertBtn = new QPushButton(tr("Export SSL Certificate..."), &dialog);
	auto* closeBtn = new QPushButton(tr("Close"), &dialog);

	actionRow->addWidget(copyBtn);
	actionRow->addWidget(openBtn);
	actionRow->addWidget(exportCertBtn);
	actionRow->addStretch();
	actionRow->addWidget(closeBtn);
	layout->addLayout(actionRow);

	connect(toggleBtn, &QPushButton::clicked, &dialog, [&]() {
		if (m_httpServerThread.isRunning())
		{
			stopHttpServerThread();
		}
		else
		{
			startHttpServerThread();
		}
		updateStatusUi();
	});

	connect(copyBtn, &QPushButton::clicked, &dialog, [&]() {
		if (auto* item = urlList->currentItem())
		{
			QApplication::clipboard()->setText(item->text());
			QMessageBox::information(&dialog, dialog.windowTitle(),
									 tr("Copied URL to clipboard:\n%1").arg(item->text()));
		}
	});

	connect(openBtn, &QPushButton::clicked, &dialog, [&]() {
		if (auto* item = urlList->currentItem())
		{
			QDesktopServices::openUrl(QUrl(item->text()));
		}
	});

	connect(exportCertBtn, &QPushButton::clicked, &dialog, [&]() {
		QString certPath = VeyonCore::filesystem().expandPath(m_configuration.tlsCertificateFile());
		if (certPath.isEmpty() || !QFile::exists(certPath))
		{
			certPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
					   + QStringLiteral("/webapi-local-cert.pem");
		}
		if (!QFile::exists(certPath))
		{
			QMessageBox::information(&dialog, dialog.windowTitle(),
									 tr("No SSL certificate found yet. Enable HTTPS in Veyon Configurator -> WebAPI and restart Veyon Master to auto-generate one."));
			return;
		}
		const QString dst = QFileDialog::getSaveFileName(&dialog, tr("Export SSL Certificate"),
														 QStringLiteral("veyon-local-ca.crt"),
														 tr("Certificate files (*.crt *.pem)"));
		if (!dst.isEmpty())
		{
			QFile::remove(dst);
			if (QFile::copy(certPath, dst))
			{
				QMessageBox::information(&dialog, dialog.windowTitle(),
										 tr("SSL certificate exported successfully."));
			}
			else
			{
				QMessageBox::warning(&dialog, dialog.windowTitle(),
									 tr("Failed to export SSL certificate."));
			}
		}
	});

	connect(closeBtn, &QPushButton::clicked, &dialog, &QDialog::accept);

	updateStatusUi();
	dialog.exec();
}


IMPLEMENT_CONFIG_PROXY(WebApiConfiguration)
