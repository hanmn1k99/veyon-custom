// SPDX-FileCopyrightText: 2026 Veyon Custom Contributors
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QDialog>
#include <QStringList>

class QLineEdit;
class QListWidget;

class WebsiteFilterDialog : public QDialog
{
	Q_OBJECT
public:
	enum class Action {
		None,
		ApplyBlock,
		ClearBlock
	};

	explicit WebsiteFilterDialog(int targetCount, QWidget* parent = nullptr);
	~WebsiteFilterDialog() override = default;

	Action selectedAction() const { return m_action; }
	QStringList checkedDomains() const;

private:
	static QString storageFilePath();
	void loadSavedDomains();
	void saveDomains() const;
	void addDomainEntry(const QString& domain, bool checked);
	void onAddClicked();
	void onRemoveClicked();
	void setAllChecked(bool checked);

	QLineEdit* m_domainEdit{nullptr};
	QListWidget* m_listWidget{nullptr};
	Action m_action{Action::None};
};
