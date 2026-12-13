/*
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */
// Reproduce the Windows SDK max macro in every platform build. Standard
// headers must be loaded first so this checks our header rather than the STL.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#pragma push_macro("max")
#undef max
#define max(a, b) windows_max_macro_must_not_expand(a, b)
#include "common/InputDelta.h"
#pragma pop_macro("max")
#include "deskflow/ISecondaryComputer.h"

#include <QCoreApplication>
#include <QTemporaryDir>
#include <QtTest>

class SecondaryInput : public ISecondaryComputer
{
public:
  void fakeMouseButton(ButtonID, bool) override
  {
  }
  void fakeMouseMove(int32_t, int32_t) override
  {
  }
  void fakeMouseRelativeMove(int32_t, int32_t) const override
  {
  }
  void fakeMouseWheel(ScrollDelta) const override
  {
  }
};

class InputDeltaTests : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void sustainedMotion_data()
  {
    QTest::addColumn<double>("scale");
    QTest::addColumn<int>("sign");
    for (double scale : {0.01, 0.1, 0.3, 0.5, 1.0, 2.5, 10.0})
      for (int sign : {-1, 1})
        QTest::newRow(qPrintable(QString("%1 at %2").arg(sign).arg(scale))) << scale << sign;
  }
  void sustainedMotion()
  {
    QFETCH(double, scale);
    QFETCH(int, sign);
    deskflow::InputDelta input;
    int sum = 0;
    for (int i = 0; i < 1000; ++i)
      sum += input.apply(sign, scale);
    QCOMPARE(sum, std::lround(sign * 1000 * scale));
  }
  void boundariesAndReset()
  {
    deskflow::InputDelta input;
    QCOMPARE(input.apply(1, 0.1), 0);
    QCOMPARE(input.apply(-1, 0.1), 0);
    QCOMPARE(input.apply(0), 0);
    input.apply(1, 0.5);
    input.reset();
    QCOMPARE(input.apply(1, 0.5), 0);
    input.reset();
    QCOMPARE(input.apply(1e100), (std::numeric_limits<int32_t>::max)());
    QCOMPARE(input.apply(-1e100), -(std::numeric_limits<int32_t>::max)());
    QCOMPARE(input.apply(0), 0);
    QCOMPARE(input.apply(100000, 3, 32767), 32767);
    QCOMPARE(input.apply(-100000, 3, 32767), -32767);
    QCOMPARE(input.apply(INFINITY), 0);
    QCOMPARE(input.apply(NAN), 0);
    QCOMPARE(input.apply(1, INFINITY), 0);
    QCOMPARE(input.apply(1, 1, 0), 0);
    QCOMPARE(input.apply(1), 1);
    QCOMPARE(deskflow::inputScale(NAN), 1);
    QCOMPARE(deskflow::inputScale(INFINITY), 1);
    QCOMPARE(deskflow::inputScale(-3), 0.01);
    QCOMPARE(deskflow::inputScale(100), 10);
  }
  void preciseScroll()
  {
    deskflow::InputDelta x, y;
    int horizontal = 0, vertical = 0;
    for (int i = 0; i < 100; ++i) {
      horizontal += x.apply(0.05, 120.0 / 40.0, 32767);
      vertical += y.apply(-0.1, 120.0 / 40.0, 32767);
    }
    QCOMPARE(horizontal, 15);
    QCOMPARE(vertical, -30);
  }
  void clientModifiers()
  {
    // Test the actual client modifier, including independent axes and inversion.
    Settings::setValue(Settings::Client::XScrollScale, 0.01);
    Settings::setValue(Settings::Client::YScrollScale, 0.1);
    Settings::setValue(Settings::Client::InvertXScroll, true);
    Settings::setValue(Settings::Client::InvertYScroll, false);
    SecondaryInput input;
    int x = 0, y = 0;
    for (int i = 0; i < 100; ++i) {
      auto delta = input.applyScrollModifier({1, 3});
      x += delta.x;
      y += delta.y;
    }
    QCOMPARE(x, -1);
    QCOMPARE(y, 30);
    input.applyScrollModifier({50, 0});
    input.resetScrollModifiers();
    QCOMPARE(input.applyScrollModifier({50, 0}).x, 0);
  }
};

int main(int argc, char **argv)
{
  QTemporaryDir temporary;
  if (!temporary.isValid())
    return 1;
  qputenv("XDG_CONFIG_HOME", temporary.path().toUtf8());
  qputenv("XDG_STATE_HOME", temporary.path().toUtf8());
  QCoreApplication app(argc, argv);
  Settings::setSettingsFile(temporary.filePath("test.ini"));
  InputDeltaTests tests;
  return QTest::qExec(&tests, argc, argv);
}
#include "InputDeltaTests.moc"
