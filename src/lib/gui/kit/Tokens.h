/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::gui::kit {

/**
 * @brief Layout constants shared by the GUI kit and the application theme.
 *
 * Everything is expressed on a 4px grid so screens keep one rhythm. The theme
 * turns these into CSS, the widgets use them for fixed sizes.
 */
namespace tokens {

inline constexpr int SpaceXs = 4;
inline constexpr int SpaceSm = 8;
inline constexpr int SpaceMd = 12;
inline constexpr int SpaceLg = 16;
inline constexpr int SpaceXl = 24;
inline constexpr int SpaceXxl = 32;

inline constexpr int RadiusSm = 6;
inline constexpr int RadiusMd = 10;
inline constexpr int RadiusLg = 14;

inline constexpr int ControlHeight = 32;
inline constexpr int NavItemHeight = 36;
inline constexpr int SidebarWidth = 264;

} // namespace tokens

} // namespace deskflow::gui::kit
