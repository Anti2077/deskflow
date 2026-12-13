/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "SearchField.h"

#include "Tokens.h"

#include <QIcon>

namespace deskflow::gui::kit {

SearchField::SearchField(QWidget *parent) : QLineEdit(parent)
{
  setObjectName(QStringLiteral("kitSearch"));
  setPlaceholderText(tr("Search"));
  setClearButtonEnabled(true);
  setMinimumHeight(tokens::ControlHeight + 2);

  const auto icon = QIcon::fromTheme(QStringLiteral("edit-find"));
  if (!icon.isNull())
    addAction(icon, QLineEdit::LeadingPosition);
}

} // namespace deskflow::gui::kit
