/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QLabel>

namespace deskflow::gui::kit {

/**
 * @brief A small rounded label that reports the state of the connection.
 */
class StatusPill : public QLabel
{
  Q_OBJECT

public:
  enum class State
  {
    Stopped,
    Running,
    Warning
  };

  explicit StatusPill(QWidget *parent = nullptr);

  void setState(State state, const QString &text);

private:
  static QString objectNameFor(State state);
};

} // namespace deskflow::gui::kit
