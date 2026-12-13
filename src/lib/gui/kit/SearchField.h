/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QLineEdit>

namespace deskflow::gui::kit {

/**
 * @brief The search box shown above settings pages.
 */
class SearchField : public QLineEdit
{
  Q_OBJECT

public:
  explicit SearchField(QWidget *parent = nullptr);
};

} // namespace deskflow::gui::kit
