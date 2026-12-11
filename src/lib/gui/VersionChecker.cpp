/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2012 Synergy App Ltd
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */
#include "VersionChecker.h"
#include "common/VersionInfo.h"
#include "update/UpdateManager.h"
#include <QDebug>
VersionChecker::VersionChecker(QObject *parent)
    : QObject(parent),
      m_updater(new deskflow::gui::update::UpdateManager(kVersion, this))
{
  connect(m_updater, &deskflow::gui::update::UpdateManager::updateAvailable, this, [this](const auto &release) {
    Q_EMIT updateFound(release.version);
  });
  connect(m_updater, &deskflow::gui::update::UpdateManager::error, this, [](const auto &error) {
    qWarning().noquote() << error;
  });
}
void VersionChecker::checkLatest() const
{
  m_updater->check();
}
