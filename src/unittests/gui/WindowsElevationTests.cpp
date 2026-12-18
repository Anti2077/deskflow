/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "gui/WindowsElevation.h"

#include <QCoreApplication>
#include <QProcess>
#include <QTest>

#ifdef Q_OS_WIN
#include <windows.h>

// shellapi.h requires Windows types and declarations from windows.h.
#include <shellapi.h>
#endif

using namespace deskflow::gui::windows;

class WindowsElevationTests : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void restartArgumentsRoundTrip_data()
  {
    QTest::addColumn<QString>("path");
    QTest::newRow("spaces") << QStringLiteral("C:\\Users\\A B\\Deskflow.conf");
    QTest::newRow("unicode") << QString::fromUtf8("C:\\用户\\设置.conf");
    QTest::newRow("quotes") << QStringLiteral("a\"b\\\"c");
    QTest::newRow("trailing slash") << QStringLiteral("C:\\path with spaces\\");
    QTest::newRow("shell literals") << QStringLiteral("x & y %USERPROFILE% $(echo)");
  }
  void restartArgumentsRoundTrip()
  {
    QFETCH(QString, path);
#ifdef Q_OS_WIN
    const auto command = (QStringLiteral("deskflow.exe ") + restartArguments(1234, path, path)).toStdWString();
    int count = 0;
    auto argv = CommandLineToArgvW(command.c_str(), &count);
    QVERIFY(argv);
    QStringList parsed;
    for (int i = 0; i < count; ++i)
      parsed << QString::fromWCharArray(argv[i]);
    LocalFree(argv);
    QCOMPARE(
        parsed, QStringList(
                    {"deskflow.exe", "--wait-for-elevated-parent", "1234", "--elevated-settings", path,
                     "--elevated-state", path}
                )
    );
#else
    Q_UNUSED(path)
    QSKIP("Windows native command-line parser is required");
#endif
  }
  void tokenStatusAndHandles()
  {
#ifdef Q_OS_WIN
    HANDLE token = nullptr;
    QVERIFY(OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token));
    TOKEN_ELEVATION expected{};
    DWORD size = 0;
    const auto ok = GetTokenInformation(token, TokenElevation, &expected, sizeof(expected), &size);
    CloseHandle(token);
    QVERIFY(ok);
    const auto state = expected.TokenIsElevated ? Elevation::Elevated : Elevation::Standard;
    QCOMPARE(processElevation(), state);
    QCOMPARE(processElevation(QCoreApplication::applicationPid()), state);
    DWORD before = 0, after = 0;
    QVERIFY(GetProcessHandleCount(GetCurrentProcess(), &before));
    for (int i = 0; i < 100; ++i)
      QCOMPARE(processElevation(QCoreApplication::applicationPid()), state);
    QVERIFY(GetProcessHandleCount(GetCurrentProcess(), &after));
    QVERIFY2(after <= before + 2, "Process or token handles leaked");
#else
    QCOMPARE(processElevation(), Elevation::Unknown);
#endif
  }
  void parentWaitRejectsInvalidIds()
  {
    QVERIFY(!waitForParentExit(0, 0));
    QVERIFY(!waitForParentExit(-1, 0));
    QVERIFY(!waitForParentExit(QCoreApplication::applicationPid(), 0));
  }
  void parentExitIsObserved()
  {
#ifdef Q_OS_WIN
    QProcess child;
    child.start(QStringLiteral("cmd.exe"), {"/d", "/c", "exit", "0"});
    QVERIFY(child.waitForStarted());
    const auto pid = child.processId();
    QVERIFY(waitForParentExit(pid, 5000));
    QVERIFY(child.waitForFinished());
    QCOMPARE(child.exitCode(), 0);
#else
    QSKIP("Windows process synchronization is required");
#endif
  }
};
QTEST_GUILESS_MAIN(WindowsElevationTests)
#include "WindowsElevationTests.moc"
