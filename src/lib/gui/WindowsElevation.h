/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>
#include <QStringList>

namespace deskflow::gui::windows {
enum class Elevation
{
  Unknown,
  Standard,
  Elevated
};
struct LaunchResult
{
  bool started = false;
  bool cancelled = false;
  unsigned long error = 0;
};
// pid=0 queries this GUI; an unobservable process stays Unknown.
Elevation processElevation(qint64 pid = 0);
QString quoteArgument(const QString &argument);
QString restartArguments(qint64 parentPid, const QString &settingsFile, const QString &stateFile);
LaunchResult requestElevatedRestart(const QString &settingsFile, const QString &stateFile);
bool waitForParentExit(qint64 pid, unsigned long timeoutMs = 15000);
} // namespace deskflow::gui::windows
