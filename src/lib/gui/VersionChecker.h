/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2012 Synergy App Ltd
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */
#pragma once
#include <QObject>
#include <QString>
namespace deskflow::gui::update {
class UpdateManager;
}
class VersionChecker : public QObject
{
  Q_OBJECT
public:
  explicit VersionChecker(QObject *parent = nullptr);
  void checkLatest() const;
  deskflow::gui::update::UpdateManager *updater() const
  {
    return m_updater;
  }
Q_SIGNALS:
  void updateFound(const QString &version);

private:
  deskflow::gui::update::UpdateManager *m_updater;
};
