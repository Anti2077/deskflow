/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "Roles.h"

#include <QStringList>
#include <QWidget>

namespace deskflow::gui::kit {

void applyRoleNames(QWidget *root)
{
  if (!root)
    return;

  // Longest role names first, a shorter role must not swallow a longer one.
  QStringList roles = {
      QStringLiteral("kitRowDescription"), QStringLiteral("kitRowTitle"),        QStringLiteral("kitPageDescription"),
      QStringLiteral("kitPageTitle"),      QStringLiteral("kitCardDescription"), QStringLiteral("kitCardTitle"),
      QStringLiteral("kitCard"),           QStringLiteral("kitSwitch"),          QStringLiteral("kitRow"),
  };

  const auto widgets = root->findChildren<QWidget *>();
  for (auto *widget : widgets) {
    const QString name = widget->objectName();
    for (const auto &role : roles) {
      if (name == role) {
        break;
      }
      if (!name.startsWith(role))
        continue;

      const QString suffix = name.mid(role.size());
      bool numeric = !suffix.isEmpty();
      for (const auto character : suffix) {
        if (!character.isDigit()) {
          numeric = false;
          break;
        }
      }

      if (numeric)
        widget->setObjectName(role);
      break;
    }
  }
}

} // namespace deskflow::gui::kit
