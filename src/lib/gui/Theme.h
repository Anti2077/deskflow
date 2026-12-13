/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::gui {

/**
 * @brief Applies the shared look of the whole GUI.
 *
 * One stylesheet drives every window: the sidebar navigation, the cards, the
 * setting rows, the primary action, the log console and the standard controls.
 * Rules are scoped by object name (kitSidebar, kitCard, kitRow, kitPrimary, ...)
 * so a widget that is not named keeps the native appearance of the platform
 * style. Colors come from the current palette, which keeps light and dark mode
 * correct without a second stylesheet.
 */
void applyApplicationTheme();

} // namespace deskflow::gui
