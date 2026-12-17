/*
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */
#include "platform/OSXScrollDelta.h"
#include <QtTest>

class OSXScrollDeltaTests : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void nativeDirections_data()
  {
    QTest::addColumn<int>("nativeX");
    QTest::addColumn<int>("nativeY");
    QTest::addColumn<int>("protocolX");
    QTest::newRow("left") << 120 << 0 << -120;
    QTest::newRow("right") << -120 << 0 << 120;
    QTest::newRow("up") << 0 << 120 << 0;
    QTest::newRow("down") << 0 << -120 << 0;
    QTest::newRow("diagonal") << -120 << 120 << 120;
    QTest::newRow("zero") << 0 << 0 << 0;
  }
  void nativeDirections()
  {
    QFETCH(int, nativeX);
    QFETCH(int, nativeY);
    QFETCH(int, protocolX);
    deskflow::OSXScrollDelta precise;
    const auto [x, y] = precise.precise(nativeX, nativeY, 1.0);
    QCOMPARE(x, protocolX);
    QCOMPARE(y, nativeY);
    const auto [wheelX, wheelY] = deskflow::OSXScrollDelta::wheel(nativeX, nativeY);
    QCOMPARE(wheelX, protocolX);
    QCOMPARE(wheelY, nativeY);
  }
  void fractionalMotionAndCalibration()
  {
    for (const double pointsPerNotch : {1.0, 40.0, 240.0}) {
      for (const int sign : {-1, 1}) {
        deskflow::OSXScrollDelta scroll;
        int x = 0, y = 0;
        for (int i = 0; i < 100; ++i) {
          const auto delta = scroll.precise(sign * 0.05, -sign * 0.1, 120.0 / pointsPerNotch);
          x += delta.first;
          y += delta.second;
        }
        QCOMPARE(x, static_cast<int>(-sign * 5 * 120 / pointsPerNotch));
        QCOMPARE(y, static_cast<int>(-sign * 10 * 120 / pointsPerNotch));
      }
    }
  }
  void reversalAndSwitchReset()
  {
    deskflow::OSXScrollDelta scroll;
    QCOMPARE(scroll.precise(0.1, 0.2, 3.0).first, 0);
    const auto reversed = scroll.precise(-0.1, -0.2, 3.0);
    QCOMPARE(reversed.first, 0);
    QCOMPARE(reversed.second, 0);
    scroll.precise(0.1, 0.2, 3.0);
    scroll.reset();
    QCOMPARE(scroll.precise(0, 0, 3.0).first, 0);
    QCOMPARE(scroll.precise(0.3, 0.1, 3.0).first, 0);
  }
  void saturationAndNoClippedTail()
  {
    deskflow::OSXScrollDelta scroll;
    const auto delta = scroll.precise(1e100, -1e100, 3.0);
    QCOMPARE(delta.first, -32767);
    QCOMPARE(delta.second, -32767);
    const auto idle = scroll.precise(0, 0, 3.0);
    QCOMPARE(idle.first, 0);
    QCOMPARE(idle.second, 0);
    const auto extreme = deskflow::OSXScrollDelta::wheel((std::numeric_limits<int32_t>::min)(), -120);
    QCOMPARE(extreme.first, (std::numeric_limits<int32_t>::max)());
    QCOMPARE(extreme.second, -120);
  }
};
QTEST_GUILESS_MAIN(OSXScrollDeltaTests)
#include "OSXScrollDeltaTests.moc"
