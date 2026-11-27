// SPDX-FileCopyrightText: 2026 Veyon Custom Contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDialog>
#include <QHash>
#include <QJsonArray>
#include <QMap>

#include "ComputerControlInterface.h"
#include "SoftwareEntry.h"

class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;
class SoftwareManagementPlugin;

class RemoteUninstallDialog : public QDialog
{
	Q_OBJECT
public:
	explicit RemoteUninstallDialog(SoftwareManagementPlugin& plugin,
								   const ComputerControlInterfaceList& targets,
								   QWidget* parent = nullptr);
	~RemoteUninstallDialog() override = default;

	void onSoftwareListReceived(const ComputerControlInterface::Pointer& computer,
								const QJsonArray& softwareList);

	void onUninstallResultReceived(const ComputerControlInterface::Pointer& computer,
								   bool success,
								   int exitCode,
								   const QString& message);

private:
	struct AggregatedSoftware
	{
		SoftwareEntry sample;
		ComputerControlInterfaceList computers;
	};

	void refreshList();
	void rebuildSoftwareTable();
	void onUninstallClicked();

	SoftwareManagementPlugin& m_plugin;
	ComputerControlInterfaceList m_targets;

	QLineEdit* m_searchEdit{nullptr};
	QLineEdit* m_extraSilentArgsEdit{nullptr};
	QLabel* m_summaryLabel{nullptr};
	QTableWidget* m_softwareTable{nullptr};
	QTableWidget* m_resultTable{nullptr};
	QPushButton* m_refreshButton{nullptr};
	QPushButton* m_uninstallButton{nullptr};

	QHash<ComputerControlInterface*, QList<SoftwareEntry>> m_softwareByComputer;
	QMap<QString, AggregatedSoftware> m_aggregated;
	QStringList m_visibleKeys;
	QHash<ComputerControlInterface*, int> m_resultRowByComputer;
};
