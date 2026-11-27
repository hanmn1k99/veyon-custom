// SPDX-FileCopyrightText: 2026 Veyon Custom Contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDialog>
#include <QHash>

#include "ComputerControlInterface.h"

class QComboBox;
class QLineEdit;
class QPushButton;
class QRadioButton;
class QTableWidget;
class SoftwareManagementPlugin;

class RemoteInstallDialog : public QDialog
{
	Q_OBJECT
public:
	explicit RemoteInstallDialog(SoftwareManagementPlugin& plugin,
								 const ComputerControlInterfaceList& targets,
								 QWidget* parent = nullptr);
	~RemoteInstallDialog() override = default;

	void updateComputerStatus(const ComputerControlInterface::Pointer& computer,
							  const QString& status,
							  const QString& details = {});

private:
	void onSourceModeChanged();
	void onBrowseFile();
	void onPresetChanged(int index);
	void onStartInstall();

	SoftwareManagementPlugin& m_plugin;
	ComputerControlInterfaceList m_targets;

	QRadioButton* m_localFileRadio{nullptr};
	QRadioButton* m_uncShareRadio{nullptr};
	QRadioButton* m_wingetRadio{nullptr};

	QLineEdit* m_sourceEdit{nullptr};
	QPushButton* m_browseButton{nullptr};
	QComboBox* m_silentPresetCombo{nullptr};
	QLineEdit* m_silentArgsEdit{nullptr};
	QPushButton* m_installButton{nullptr};

	QTableWidget* m_statusTable{nullptr};
	QHash<ComputerControlInterface*, int> m_rowByComputer;
};
