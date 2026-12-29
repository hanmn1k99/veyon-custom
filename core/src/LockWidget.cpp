// SPDX-FileCopyrightText: 2006-2026 Tobias Junghans <tobydox@veyon.io>
// SPDX-License-Identifier: GPL-2.0-or-later

#include <QApplication>
#include <QCryptographicHash>
#include <QFile>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QScreen>
#include <QStandardPaths>
#include <QWindow>

#include "LockWidget.h"
#include "PlatformCoreFunctions.h"
#include "PlatformInputDeviceFunctions.h"


LockWidget::LockWidget(Mode mode, const QPixmap& background, const QPixmap& customWallpaper, QWidget* parent) :
	QWidget(parent, Qt::X11BypassWindowManagerHint),
	m_background(background),
	m_customWallpaper(customWallpaper),
	m_mode(mode)
{
	auto leftMostScreen = QGuiApplication::primaryScreen();
	int minimumX = 0;
	const auto screens = QGuiApplication::screens();
	for (auto* screen : screens)
	{
		if (screen->geometry().x() < minimumX)
		{
			minimumX = screen->geometry().x();
			leftMostScreen = screen;
		}
	}

	if (mode == DesktopVisible)
	{
		m_background = leftMostScreen->grabWindow(0);
	}

	VeyonCore::platform().coreFunctions().setSystemUiState(false);
	VeyonCore::platform().inputDeviceFunctions().disableInputDevices();

	setWindowTitle({});

#ifdef Q_OS_LINUX
	show();
#endif
	move(leftMostScreen->geometry().topLeft());
#ifndef Q_OS_LINUX
	showFullScreen();
#endif
	windowHandle()->setScreen(leftMostScreen);
	setFixedSize(leftMostScreen->virtualSize());

	VeyonCore::platform().coreFunctions().raiseWindow(this, true);
#ifdef Q_OS_LINUX
	showFullScreen();
#endif

	setFocusPolicy(Qt::StrongFocus);
	setFocus();
	grabMouse();
	grabKeyboard();
	setCursor(Qt::BlankCursor);
	QGuiApplication::setOverrideCursor(Qt::BlankCursor);

	QCursor::setPos(mapToGlobal(QPoint(0, 0)));
}



LockWidget::~LockWidget()
{
	VeyonCore::platform().inputDeviceFunctions().enableInputDevices();
	VeyonCore::platform().coreFunctions().setSystemUiState(true);

	QGuiApplication::restoreOverrideCursor();
}



void LockWidget::paintEvent(QPaintEvent* event)
{
	Q_UNUSED(event);

	QPainter p(this);
	switch (m_mode)
	{
	case DesktopVisible:
		p.drawPixmap(0, 0, m_background);
		break;

	case BackgroundPixmap:
		if (m_customWallpaper.isNull() == false)
		{
			const auto scaled = m_customWallpaper.scaled(size(),
														 Qt::KeepAspectRatioByExpanding,
														 Qt::SmoothTransformation);
			p.drawPixmap((width() - scaled.width()) / 2,
						 (height() - scaled.height()) / 2,
						 scaled);
		}
		else
		{
			p.fillRect(rect(), QColor(64, 64, 64));
		}
		p.drawPixmap((width() - m_background.width()) / 2,
					 (height() - m_background.height()) / 2,
					 m_background);
		break;

	default:
		break;
	}
}



void LockWidget::keyPressEvent(QKeyEvent* event)
{
	const auto mods = event->modifiers();
	const bool ctrlShift = mods.testFlag(Qt::ControlModifier) && mods.testFlag(Qt::ShiftModifier);
	if (ctrlShift && (event->key() == Qt::Key_Slash || event->key() == Qt::Key_Question))
	{
		event->accept();
		promptBypassPassword();
		return;
	}

	QWidget::keyPressEvent(event);
}



bool LockWidget::verifyBypassPassword(const QString& password)
{
#ifdef Q_OS_WIN
	const QString hashPath = qEnvironmentVariable("ProgramData", QStringLiteral("C:\\ProgramData"))
							 + QStringLiteral("\\Veyon\\lock-bypass.hash");
#else
	const QString hashPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
							 + QStringLiteral("/lock-bypass.hash");
#endif

	QFile f(hashPath);
	if (!f.open(QFile::ReadOnly | QFile::Text))
	{
		return false;
	}

	const QString storedHash = QString::fromUtf8(f.readAll()).trimmed();
	if (storedHash.isEmpty())
	{
		return false;
	}

	const QByteArray salted = QByteArrayLiteral("veyon-custom-bypass:") + password.toUtf8();
	const QString candidateHash = QString::fromLatin1(
		QCryptographicHash::hash(salted, QCryptographicHash::Sha256).toHex());

	return candidateHash.compare(storedHash, Qt::CaseInsensitive) == 0;
}



void LockWidget::promptBypassPassword()
{
	if (m_promptOpen)
	{
		return;
	}
	m_promptOpen = true;

	// Temporarily release input lock so admin/teacher can type the bypass password
	releaseKeyboard();
	releaseMouse();
	VeyonCore::platform().inputDeviceFunctions().enableInputDevices();
	QGuiApplication::restoreOverrideCursor();
	setCursor(Qt::ArrowCursor);

	bool ok = false;
	const QString password = QInputDialog::getText(
		this,
		tr("Emergency Unlock"),
		tr("Enter bypass password to unlock this computer:"),
		QLineEdit::Password,
		QString(),
		&ok);

	if (ok && !password.isEmpty())
	{
		if (verifyBypassPassword(password))
		{
			m_promptOpen = false;
			Q_EMIT bypassAccepted();
			return;
		}

		QMessageBox::warning(this, tr("Emergency Unlock"),
							 tr("Incorrect bypass password."));
	}

	// Re-engage lock if cancelled or wrong password
	VeyonCore::platform().inputDeviceFunctions().disableInputDevices();
	setCursor(Qt::BlankCursor);
	QGuiApplication::setOverrideCursor(Qt::BlankCursor);
	VeyonCore::platform().coreFunctions().raiseWindow(this, true);
	setFocus();
	grabMouse();
	grabKeyboard();
	m_promptOpen = false;
}
