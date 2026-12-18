/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "WindowsElevation.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <limits>

#ifdef Q_OS_WIN
#include <windows.h>

// shellapi.h requires Windows types and declarations from windows.h.
#include <shellapi.h>
#endif

namespace deskflow::gui::windows {
QString quoteArgument(const QString &argument)
{
  // CommandLineToArgvW/CRT quoting: backslashes immediately before a quote or the closing quote double.
  QString result = QStringLiteral("\"");
  int slashes = 0;
  for (const auto ch : argument) {
    if (ch == QLatin1Char('\\')) {
      ++slashes;
      continue;
    }
    if (ch == QLatin1Char('"')) {
      result += QString(slashes * 2 + 1, QLatin1Char('\\'));
    } else {
      result += QString(slashes, QLatin1Char('\\'));
    }
    result += ch;
    slashes = 0;
  }
  result += QString(slashes * 2, QLatin1Char('\\'));
  return result + QLatin1Char('"');
}

QString restartArguments(qint64 parentPid, const QString &settingsFile, const QString &stateFile)
{
  return QStringLiteral("--wait-for-elevated-parent %1 --elevated-settings %2 --elevated-state %3")
      .arg(QString::number(parentPid), quoteArgument(settingsFile), quoteArgument(stateFile));
}

Elevation processElevation(qint64 pid)
{
#ifdef Q_OS_WIN
  if (pid < 0 || static_cast<quint64>(pid) > (std::numeric_limits<DWORD>::max)())
    return Elevation::Unknown;
  HANDLE process =
      pid == 0 ? GetCurrentProcess() : OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(pid));
  if (!process)
    return Elevation::Unknown;
  HANDLE token = nullptr;
  const bool opened = OpenProcessToken(process, TOKEN_QUERY, &token) != FALSE;
  if (pid != 0)
    CloseHandle(process);
  if (!opened)
    return Elevation::Unknown;
  TOKEN_ELEVATION elevation{};
  DWORD size = 0;
  const bool known = GetTokenInformation(token, TokenElevation, &elevation, sizeof(elevation), &size) != FALSE;
  CloseHandle(token);
  return !known ? Elevation::Unknown : elevation.TokenIsElevated ? Elevation::Elevated : Elevation::Standard;
#else
  Q_UNUSED(pid)
  return Elevation::Unknown;
#endif
}

LaunchResult requestElevatedRestart(const QString &settingsFile, const QString &stateFile)
{
#ifdef Q_OS_WIN
  const auto executable = QDir::toNativeSeparators(QCoreApplication::applicationFilePath()).toStdWString();
  const auto directory = QDir::toNativeSeparators(QCoreApplication::applicationDirPath()).toStdWString();
  const auto arguments = restartArguments(QCoreApplication::applicationPid(), settingsFile, stateFile).toStdWString();
  SHELLEXECUTEINFOW info{};
  info.cbSize = sizeof(info);
  info.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
  info.lpVerb = L"runas";
  info.lpFile = executable.c_str();
  info.lpParameters = arguments.c_str();
  info.lpDirectory = directory.c_str();
  info.nShow = SW_SHOWNORMAL;
  if (!ShellExecuteExW(&info)) {
    const auto error = GetLastError();
    return {false, error == ERROR_CANCELLED, error};
  }
  if (!info.hProcess)
    return {};
  const auto status = WaitForSingleObject(info.hProcess, 0);
  CloseHandle(info.hProcess);
  return {status == WAIT_TIMEOUT, false, 0};
#else
  Q_UNUSED(settingsFile)
  Q_UNUSED(stateFile)
  return {};
#endif
}

bool waitForParentExit(qint64 pid, unsigned long timeoutMs)
{
#ifdef Q_OS_WIN
  if (pid <= 0 || pid == QCoreApplication::applicationPid() ||
      static_cast<quint64>(pid) > (std::numeric_limits<DWORD>::max)())
    return false;
  HANDLE process = OpenProcess(SYNCHRONIZE, FALSE, static_cast<DWORD>(pid));
  if (!process)
    return GetLastError() == ERROR_INVALID_PARAMETER; // parent has already exited
  const auto result = WaitForSingleObject(process, timeoutMs);
  CloseHandle(process);
  return result == WAIT_OBJECT_0;
#else
  Q_UNUSED(pid)
  Q_UNUSED(timeoutMs)
  return false;
#endif
}
} // namespace deskflow::gui::windows
