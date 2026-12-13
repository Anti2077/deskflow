/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QHash>
#include <QString>
#include <QWidget>

class QButtonGroup;
class QPushButton;
class QVBoxLayout;

namespace deskflow::gui::kit {

/**
 * @brief The sidebar used by the settings and server configuration windows.
 *
 * One row per page: a checkable button with an optional theme icon. Selecting
 * a row reports its id, the owner switches the page.
 */
class SidebarNav : public QWidget
{
  Q_OBJECT

public:
  explicit SidebarNav(QWidget *parent = nullptr);

  void addItem(const QString &id, const QString &title, const QString &iconName = {});
  void addSection(const QString &title);
  void addStretch();

  void setCurrentId(const QString &id);
  void setItemEnabled(const QString &id, bool enabled);
  QString currentId() const;

Q_SIGNALS:
  void currentChanged(const QString &id);

private:
  QVBoxLayout *m_layout = nullptr;
  QButtonGroup *m_group = nullptr;
  QHash<int, QString> m_ids;
  QHash<QString, QPushButton *> m_buttons;
  int m_nextId = 0;
};

} // namespace deskflow::gui::kit
