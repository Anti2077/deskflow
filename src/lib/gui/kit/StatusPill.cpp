/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "StatusPill.h"

#include <QStyle>

namespace deskflow::gui::kit {

StatusPill::StatusPill(QWidget *parent) : QLabel(parent)
{
  setAlignment(Qt::AlignCenter);
  setState(State::Stopped, QString());
}

QString StatusPill::objectNameFor(State state)
{
  switch (state) {
  case State::Running:
    return QStringLiteral("kitStatusPillRunning");
  case State::Warning:
    return QStringLiteral("kitStatusPillWarning");
  case State::Stopped:
    break;
  }
  return QStringLiteral("kitStatusPillStopped");
}

void StatusPill::setState(State state, const QString &text)
{
  setText(text);
  setObjectName(objectNameFor(state));

  if (auto *style = this->style()) {
    style->unpolish(this);
    style->polish(this);
  }
  update();
}

} // namespace deskflow::gui::kit
