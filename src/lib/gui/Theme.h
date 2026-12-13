/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::gui {

/**
 * @brief Applies the shared look of the GUI: type scale, grouped cards and the
 * primary action button.
 *
 * Every rule is scoped to an object name, so widgets that are not listed keep
 * the native appearance of the platform style. Colors are derived from the
 * current palette, which keeps light and dark mode correct without a second
 * stylesheet.
 */
void applyApplicationTheme();

} // namespace deskflow::gui
