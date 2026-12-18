/*
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */
#pragma once
#include <QString>

namespace deskflow::gui {
bool ensureMacAccessibility(const QString &version, const QString &previousVersion);
} // namespace deskflow::gui
