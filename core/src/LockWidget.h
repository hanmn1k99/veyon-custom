// SPDX-FileCopyrightText: 2006-2026 Tobias Junghans <tobydox@veyon.io>
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QPixmap>
#include <QWidget>

#include "VeyonCore.h"


class VEYON_CORE_EXPORT LockWidget : public QWidget
{
	Q_OBJECT
public:
	enum Mode {
		DesktopVisible,
		BackgroundPixmap,
		NoBackground
	};

	explicit LockWidget(Mode mode,
						const QPixmap& background = QPixmap(),
						const QPixmap& customWallpaper = QPixmap(),
						QWidget* parent = nullptr);
	~LockWidget() override;

Q_SIGNALS:
	void bypassAccepted();

private:
	void paintEvent(QPaintEvent*) override;
	void keyPressEvent(QKeyEvent* event) override;

	static bool verifyBypassPassword(const QString& password);
	void promptBypassPassword();

	QPixmap m_background;
	QPixmap m_customWallpaper;
	Mode m_mode;
	bool m_promptOpen{false};
};
