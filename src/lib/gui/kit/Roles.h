/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

class QWidget;

namespace deskflow::gui::kit {

/**
 * @brief Restores the role names the theme and the filter look for.
 *
 * Qt Designer files may reuse one role name for several widgets; uic then
 * renames the later ones by appending a number, which would stop the
 * stylesheet from matching them. This walks the widget tree and gives every
 * widget whose name is a role name plus a number the plain role name again.
 */
void applyRoleNames(QWidget *root);

} // namespace deskflow::gui::kit
