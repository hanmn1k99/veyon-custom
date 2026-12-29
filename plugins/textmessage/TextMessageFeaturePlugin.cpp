// SPDX-FileCopyrightText: 2017-2026 Tobias Junghans <tobydox@veyon.io>
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QApplication>
#include <QDesktopServices>
#include <QDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QScreen>
#include <QTextBrowser>
#include <QVBoxLayout>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

#include "ComputerControlInterface.h"
#include "FeatureWorkerManager.h"
#include "PlatformCoreFunctions.h"
#include "TextMessageDialog.h"
#include "TextMessageFeaturePlugin.h"
#include "TextMessageSanitizer.h"
#include "VeyonMasterInterface.h"
#include "VeyonServerInterface.h"


TextMessageFeaturePlugin::TextMessageFeaturePlugin(QObject* parent) :
	QObject(parent),
	m_textMessageFeature(Feature(QStringLiteral("TextMessage"),
								 Feature::Flag::Action | Feature::Flag::AllComponents,
								 Feature::Uid("e75ae9c8-ac17-4d00-8f0d-019348346208"),
								 Feature::Uid(),
								 tr("Text message"), {},
								 tr("Use this function to send a text message to all "
									"users e.g. to assign them new tasks."),
								 QStringLiteral(":/textmessage/dialog-information.png"))),
	m_features({m_textMessageFeature})
{
}



const FeatureList& TextMessageFeaturePlugin::featureList() const
{
	return m_features;
}



bool TextMessageFeaturePlugin::controlFeature(Feature::Uid featureUid,
											  Operation operation,
											  const QVariantMap& arguments,
											  const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (operation != Operation::Start)
	{
		return false;
	}

	if (featureUid == m_textMessageFeature.uid())
	{
		const auto text = arguments.value(argToString(Argument::Text)).toString();
		const auto icon = arguments.value(argToString(Argument::Icon)).toInt();
		const auto title = arguments.value(argToString(Argument::Title)).toString();

		sendFeatureMessage(FeatureMessage{featureUid, FeatureCommand::ShowTextMessage}
							   .addArgument(Argument::Text, text)
							   .addArgument(Argument::Icon, icon)
							   .addArgument(Argument::Title, title),
						   computerControlInterfaces);

		return true;
	}

	return false;
}



bool TextMessageFeaturePlugin::startFeature(VeyonMasterInterface& master, const Feature& feature,
											const ComputerControlInterfaceList& computerControlInterfaces)
{
	if (feature.uid() != m_textMessageFeature.uid())
	{
		return false;
	}

	QString textMessage;
	QString messageTitle;

	TextMessageDialog(textMessage, messageTitle, master.mainWindow()).exec();

	if (textMessage.isEmpty() == false)
	{
		controlFeature(m_textMessageFeature.uid(), Operation::Start,
					   {{argToString(Argument::Text), textMessage},
						{argToString(Argument::Icon), QMessageBox::Information},
						{argToString(Argument::Title), messageTitle}},
					   computerControlInterfaces);
	}

	return true;
}



bool TextMessageFeaturePlugin::handleFeatureMessage(VeyonServerInterface& server,
													const MessageContext& messageContext,
													const FeatureMessage& message)
{
	Q_UNUSED(messageContext)

	if (m_textMessageFeature.uid() == message.featureUid())
	{
		// forward message to worker
		server.featureWorkerManager().sendMessageToUnmanagedSessionWorker(message);

		return true;
	}

	return false;
}



bool TextMessageFeaturePlugin::handleFeatureMessage(VeyonWorkerInterface& worker, const FeatureMessage& message)
{
	Q_UNUSED(worker);

	if (message.featureUid() == m_textMessageFeature.uid())
	{
		auto title = TextMessageSanitizer::sanitizeTitle(message.argument(Argument::Title).toString());
		if (title.isEmpty())
		{
			title = tr("Message from teacher");
		}

		const auto text = message.argument(Argument::Text).toString();
		if (text.size() > TextMessageSanitizer::MaxTextLength)
		{
			vWarning() << "text message exceeds length limit, truncating";
		}

		auto* dialog = new QDialog(nullptr,
								   Qt::Window | Qt::WindowStaysOnTopHint | Qt::WindowTitleHint | Qt::CustomizeWindowHint);
		dialog->setWindowTitle(title);
		dialog->setMinimumSize(680, 420);
		dialog->resize(720, 460);
		dialog->setAttribute(Qt::WA_DeleteOnClose);

		auto* mainLayout = new QVBoxLayout(dialog);
		mainLayout->setContentsMargins(0, 0, 0, 16);
		mainLayout->setSpacing(12);

		// Prominent top banner
		auto* headerWidget = new QWidget(dialog);
		headerWidget->setStyleSheet(QStringLiteral("background-color: #0284c7; color: white;"));
		auto* headerLayout = new QHBoxLayout(headerWidget);
		headerLayout->setContentsMargins(20, 14, 20, 14);

		auto* iconLabel = new QLabel(headerWidget);
		iconLabel->setPixmap(QPixmap(QStringLiteral(":/textmessage/dialog-information.png"))
								 .scaled(36, 36, Qt::KeepAspectRatio, Qt::SmoothTransformation));
		headerLayout->addWidget(iconLabel);

		auto* titleLabel = new QLabel(title, headerWidget);
		titleLabel->setStyleSheet(QStringLiteral("font-size: 18pt; font-weight: bold; color: white;"));
		titleLabel->setWordWrap(true);
		headerLayout->addWidget(titleLabel, 1);

		mainLayout->addWidget(headerWidget);

		// Large, clear message body
		auto* textBrowser = new QTextBrowser(dialog);
		textBrowser->setOpenLinks(false);
		textBrowser->setOpenExternalLinks(false);
		textBrowser->setStyleSheet(QStringLiteral(
			"QTextBrowser { font-size: 16pt; padding: 14px; border: 1px solid #cbd5e1; "
			"border-radius: 8px; margin-left: 18px; margin-right: 18px; }"));
		textBrowser->document()->setDefaultStyleSheet(
			QStringLiteral("body, p, div, span, li { font-size: 16pt; }"));
		textBrowser->setHtml(TextMessageSanitizer::sanitizeHtml(text));

		connect(textBrowser, &QTextBrowser::anchorClicked, textBrowser, [](const QUrl& link) {
			if (TextMessageSanitizer::isAllowedLink(link))
			{
				QDesktopServices::openUrl(link);
			}
			else
			{
				vWarning() << "refusing to open link with disallowed scheme" << link.scheme();
			}
		});

		mainLayout->addWidget(textBrowser, 1);

		// Big clear OK button
		auto* btnRow = new QHBoxLayout();
		btnRow->setContentsMargins(18, 0, 18, 0);
		auto* okButton = new QPushButton(tr("OK"), dialog);
		okButton->setMinimumSize(160, 44);
		okButton->setStyleSheet(QStringLiteral(
			"QPushButton { font-size: 14pt; font-weight: bold; background-color: #0284c7; "
			"color: white; border: none; border-radius: 8px; padding: 8px 24px; }"
			"QPushButton:hover { background-color: #0369a1; }"));
		connect(okButton, &QPushButton::clicked, dialog, &QDialog::accept);
		btnRow->addStretch();
		btnRow->addWidget(okButton);
		btnRow->addStretch();
		mainLayout->addLayout(btnRow);

		// Center on primary screen
		if (auto* screen = QGuiApplication::primaryScreen())
		{
			const QRect avail = screen->availableGeometry();
			dialog->move(avail.center() - dialog->rect().center());
		}

		QApplication::beep();
		dialog->show();
		VeyonCore::platform().coreFunctions().raiseWindow(dialog, true);

#ifdef Q_OS_WIN
		SetWindowPos(reinterpret_cast<HWND>(dialog->winId()),
					 HWND_TOPMOST, 0, 0, 0, 0,
					 SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
#endif

		return true;
	}

	return true;
}
