/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

class QWidget;
class QString;

namespace deskflow::gui::kit {

/**
 * @brief Shows only the settings rows and groups of @p page that match @p text.
 *
 * A row is any widget whose object name starts with "kitRow"; a group is a
 * group box that has no group box above it. Widgets hidden by the application
 * itself are left alone: the filter only restores what it hid itself.
 */
void applyFilter(QWidget *page, const QString &text);

} // namespace deskflow::gui::kit
