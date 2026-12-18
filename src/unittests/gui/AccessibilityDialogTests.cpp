/*
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */
#include "gui/dialogs/AccessibilityDialog.h"

#include <QApplication>
#include <QDir>
#include <QLabel>
#include <QPushButton>
#include <QSignalSpy>
#include <QTest>
#include <QTimer>
#include <QTranslator>

using namespace deskflow::gui;

class AccessibilityDialogTests : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void trustedContinuesWithoutPrompt()
  {
    int prompts = 0;
    AccessibilityDialog dialog({[] { return true; }, [&] { ++prompts; }, [] {}, [] { return QString(); }}, false);
    QSignalSpy finished(&dialog, &QDialog::finished);
    dialog.show();
    QTRY_COMPARE(finished.count(), 1);
    QCOMPARE(dialog.result(), int(QDialog::Accepted));
    QCOMPARE(prompts, 0);
  }
  void deniedStaysOpenAndCanOpenSettings()
  {
    int prompts = 0, settings = 0;
    AccessibilityDialog dialog(
        {[] { return false; }, [&] { ++prompts; }, [&] { ++settings; }, [] { return QString(); }}, false
    );
    QSignalSpy finished(&dialog, &QDialog::finished);
    dialog.show();
    QTRY_COMPARE(prompts, 1);
    if (!qEnvironmentVariable("DESKFLOW_TEST_TRANSLATION").isEmpty()) {
      QCOMPARE(dialog.windowTitle(), QString::fromUtf8("辅助功能权限"));
      QVERIFY(dialog.findChild<QLabel *>("permissionStatus")->text().contains(QString::fromUtf8("无需退出")));
    }
    QTest::qWait(850);
    QVERIFY(dialog.isVisible());
    QCOMPARE(finished.count(), 0);
    QCOMPARE(prompts, 1);
    dialog.findChild<QPushButton *>("openSettings")->click();
    QCOMPARE(settings, 1);
    const auto capture = qEnvironmentVariable("DESKFLOW_UI_CAPTURE_DIR");
    if (!capture.isEmpty()) {
      QVERIFY(QDir().mkpath(capture));
      QVERIFY(dialog.grab().save(capture + "/accessibility-wait.png"));
    }
  }
  void grantContinuesInSameProcess()
  {
    bool trusted = false;
    int prompts = 0;
    AccessibilityDialog dialog({[&] { return trusted; }, [&] { ++prompts; }, [] {}, [] { return QString(); }}, false);
    QSignalSpy finished(&dialog, &QDialog::finished);
    dialog.show();
    QTRY_COMPARE(prompts, 1);
    trusted = true;
    QTRY_COMPARE_WITH_TIMEOUT(finished.count(), 1, 2000);
    QCOMPARE(dialog.result(), int(QDialog::Accepted));
    QCOMPARE(prompts, 1);
  }
  void resetFailureStaysOpenAndRetries()
  {
    bool fail = true, trusted = false;
    int resets = 0, prompts = 0;
    AccessibilityDialog dialog(
        {[&] { return trusted; }, [&] { ++prompts; }, [] {},
         [&] {
           ++resets;
           return fail ? QStringLiteral("reset failed") : QString();
         }},
        true
    );
    QSignalSpy finished(&dialog, &QDialog::finished);
    dialog.show();
    QTRY_COMPARE(resets, 1);
    QCOMPARE(prompts, 0);
    QVERIFY(dialog.isVisible());
    QCOMPARE(dialog.findChild<QLabel *>("permissionStatus")->text(), QStringLiteral("reset failed"));
    QCOMPARE(finished.count(), 0);
    fail = false;
    dialog.findChild<QPushButton *>("resetPermission")->click();
    QCOMPARE(resets, 2);
    QCOMPARE(prompts, 1);
    trusted = true;
    QTRY_COMPARE(finished.count(), 1);
  }
  void resetBeforeCheckingOldGrant()
  {
    bool trusted = true;
    int resets = 0, prompts = 0;
    AccessibilityDialog dialog(
        {[&] { return trusted; }, [&] { ++prompts; }, [] {},
         [&] {
           ++resets;
           trusted = false;
           return QString();
         }},
        true
    );
    QSignalSpy finished(&dialog, &QDialog::finished);
    dialog.show();
    QTRY_COMPARE(prompts, 1);
    QCOMPARE(resets, 1);
    QCOMPARE(finished.count(), 0);
    trusted = true;
    dialog.findChild<QPushButton *>("checkPermission")->click();
    QCOMPARE(dialog.result(), int(QDialog::Accepted));
    QCOMPARE(finished.count(), 1);
  }
  void nestedGuideDoesNotQuitApplication()
  {
    bool trusted = false;
    const auto original = qApp->quitOnLastWindowClosed();
    QTimer::singleShot(25, [&] { trusted = true; });
    QVERIFY(waitForAccessibility({[&] { return trusted; }, [] {}, [] {}, [] { return QString(); }}, false));
    QCOMPARE(qApp->quitOnLastWindowClosed(), original);
    // A normal application event loop must still run after the guide closes.
    bool continued = false;
    QEventLoop loop;
    QTimer::singleShot(0, &loop, [&] {
      continued = true;
      loop.quit();
    });
    loop.exec();
    QVERIFY(continued);
  }
  void userCanQuitWhileDenied()
  {
    AccessibilityDialog dialog({[] { return false; }, [] {}, [] {}, [] { return QString(); }}, false);
    QSignalSpy finished(&dialog, &QDialog::finished);
    dialog.show();
    QTest::qWait(10);
    dialog.findChild<QPushButton *>("quitPermission")->click();
    QCOMPARE(dialog.result(), int(QDialog::Rejected));
    QCOMPARE(finished.count(), 1);
  }
};

int main(int argc, char **argv)
{
  QApplication app(argc, argv);
  QTranslator translator;
  const auto translation = qEnvironmentVariable("DESKFLOW_TEST_TRANSLATION");
  if (!translation.isEmpty()) {
    if (!translator.load(translation))
      return 2;
    app.installTranslator(&translator);
  }
  AccessibilityDialogTests tests;
  return QTest::qExec(&tests, argc, argv);
}
#include "AccessibilityDialogTests.moc"
