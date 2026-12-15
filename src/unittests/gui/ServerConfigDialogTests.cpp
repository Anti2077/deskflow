/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "common/I18N.h"
#include "common/Settings.h"
#include "gui/Theme.h"
#include "gui/config/ServerConfig.h"
#include "gui/dialogs/ServerConfigDialog.h"
#include "gui/kit/SidebarNav.h"
#include "gui/widgets/ComputerSetupView.h"

#include <QApplication>
#include <QCheckBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTest>

class ServerConfigDialogTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase()
  {
    QVERIFY(m_settings.isValid());
    Settings::setSettingsFile(m_settings.filePath("settings.ini"));
    Settings::setStateFile(m_settings.filePath("state.ini"));
    Settings::setValue(Settings::Server::SwitchDelay, 250);
    Settings::setValue(Settings::Server::SwitchDoubleTap, 300);
    Settings::setValue(Settings::Server::Heartbeat, 5000);
    Settings::setValue(Settings::Server::MacScrollPointsPerNotch, 120.0);
    const auto language = qEnvironmentVariable("DESKFLOW_UI_LANGUAGE");
    if (!language.isEmpty()) {
      Settings::setValue(Settings::Core::Language, language);
      I18N::instance();
    }
    deskflow::gui::applyApplicationTheme();
  }

  void storedValuesKeepTheirRangeAndUnits()
  {
    ServerConfig config;
    ServerConfigDialog dialog(nullptr, config);
    const auto check = [&dialog](const char *name, int value, int step, int maximum, const QString &unit) {
      const auto *spin = dialog.findChild<QSpinBox *>(name);
      QVERIFY(spin);
      QCOMPARE(spin->value(), value);
      QCOMPARE(spin->singleStep(), step);
      QCOMPARE(spin->maximum(), maximum);
      QCOMPARE(spin->suffix(), QCoreApplication::translate("ServerConfigDialog", unit.toUtf8().constData()));
    };
    check("sbSwitchDelay", 250, 10, 10000, QStringLiteral("ms"));
    check("sbSwitchDoubleTap", 300, 10, 10000, QStringLiteral("ms"));
    check("sbHeartbeat", 5000, 1000, 30000, QStringLiteral("ms"));
    check("sbClipboardSizeLimit", 3, 1, 10000, QStringLiteral("MB"));
    auto *scroll = dialog.findChild<QDoubleSpinBox *>("sbMacScrollPoints");
    QVERIFY(scroll);
    QCOMPARE(scroll->value(), 120.0);
    scroll->setValue(240.0);
    QCOMPARE(scroll->value(), 240.0);
    auto *speed = dialog.findChild<QDoubleSpinBox *>("sbPointerScale");
    QVERIFY(speed);
    QCOMPARE(speed->minimum(), 0.1);
    QCOMPARE(speed->maximum(), 10.0);
  }

  void canvasUsesAvailableHeight()
  {
    ServerConfig config;
    config.addClient(QStringLiteral("client-with-a-long-computer-name"));
    ServerConfigDialog dialog(nullptr, config);
    dialog.resize(1040, 700);
    dialog.show();
    QTest::qWait(50);
    auto *view = dialog.findChild<ComputerSetupView *>("computerSetupView");
    QVERIFY(view);
    QVERIFY2(view->height() >= 240, qPrintable(QString::number(view->height())));
    const int previous = view->height();
    const int previousDialogHeight = dialog.height();
    dialog.resize(1040, 900);
    QTest::qWait(50);
    // Cocoa may constrain a large window to the available screen height.
    QVERIFY(view->height() >= previous + dialog.height() - previousDialogHeight - 8);
    capture(dialog, "computers");
    dialog.resize(960, 620);
    QTest::qWait(50);
    QVERIFY(view->height() >= 240);
  }

  void advancedPageScrollsAndControlsRemainUsable()
  {
    ServerConfig config;
    ServerConfigDialog dialog(nullptr, config);
    dialog.resize(1040, 700);
    dialog.show();
    auto *nav = dialog.findChild<deskflow::gui::kit::SidebarNav *>();
    QVERIFY(nav);
    QPushButton *advanced = nullptr;
    for (auto *button : nav->findChildren<QPushButton *>()) {
      if (button->text() == QCoreApplication::translate("ServerConfigDialog", "Advanced"))
        advanced = button;
    }
    QVERIFY(advanced);
    QTest::mouseClick(advanced, Qt::LeftButton);
    QTest::qWait(50);
    auto *page = dialog.findChild<QWidget *>("tabAdvanced");
    QVERIFY(page);
    QVERIFY(page->isVisible());
    const auto areas = dialog.findChildren<QScrollArea *>();
    QScrollArea *area = nullptr;
    for (auto *candidate : areas) {
      if (candidate->widget() == page)
        area = candidate;
    }
    QVERIFY(area);
    area->verticalScrollBar()->setValue(0);
    QTest::qWait(20);
    const auto *title = page->findChild<QLabel *>("kitPageTitle");
    QVERIFY(title);
    QVERIFY(title->height() >= title->sizeHint().height());
    QCOMPARE(area->horizontalScrollBar()->maximum(), 0);
    auto *enableDelay = dialog.findChild<QCheckBox *>("cbSwitchDelay");
    auto *delay = dialog.findChild<QSpinBox *>("sbSwitchDelay");
    QVERIFY(enableDelay && delay);
    enableDelay->setChecked(true);
    QVERIFY(delay->isEnabled());
    delay->setValue(250);
    delay->stepUp();
    QCOMPARE(delay->value(), 260);
    capture(dialog, "advanced-top");
    area->verticalScrollBar()->setValue(area->verticalScrollBar()->maximum());
    QTest::qWait(20);
    auto *external = dialog.findChild<QGroupBox *>("groupExternalConfig");
    auto *path = dialog.findChild<QLineEdit *>("lineConfigFile");
    QVERIFY(external && path);
    external->setChecked(false);
    QVERIFY(!path->isEnabled());
    external->setChecked(true);
    QVERIFY(path->isEnabled());
    capture(dialog, "advanced-bottom");
  }

  void cleanupTestCase()
  {
    qApp->setStyleSheet({});
  }

private:
  void capture(QWidget &widget, const QString &name)
  {
    const QString directory = qEnvironmentVariable("DESKFLOW_UI_CAPTURE_DIR");
    if (directory.isEmpty())
      return;
    QVERIFY(QDir().mkpath(directory));
    QVERIFY(widget.grab().save(QDir(directory).filePath(name + QStringLiteral(".png"))));
  }

  QTemporaryDir m_settings;
};

QTEST_MAIN(ServerConfigDialogTests)
#include "ServerConfigDialogTests.moc"
