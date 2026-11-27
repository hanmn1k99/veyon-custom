// SPDX-FileCopyrightText: 2026 Veyon Custom Contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDialog>
#include <QJsonArray>

class QTableWidget;
class QTabWidget;

class QuickLaunchManagerDialog : public QDialog
{
	Q_OBJECT
public:
	explicit QuickLaunchManagerDialog(const QJsonArray& applications,
									  const QJsonArray& websites,
									  QWidget* parent = nullptr);
	~QuickLaunchManagerDialog() override = default;

	QJsonArray applications() const;
	QJsonArray websites() const;

private:
	QWidget* createTab(QTableWidget*& table, const QString& pathHeader, bool isWebsite);
	void populateTable(QTableWidget* table, const QJsonArray& items);
	QJsonArray extractTable(QTableWidget* table, bool isWebsite) const;

	void addItem(QTableWidget* table, bool isWebsite);
	void editItem(QTableWidget* table, bool isWebsite);
	void removeSelectedItem(QTableWidget* table);
	void moveSelectedItem(QTableWidget* table, int delta);
	void exportToJson();
	void importFromJson();

	QTabWidget* m_tabWidget{nullptr};
	QTableWidget* m_appsTable{nullptr};
	QTableWidget* m_websitesTable{nullptr};
};
