/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */
#include "common/Settings.h"
#include "gui/Theme.h"
#include "gui/dialogs/ClientConfigDialog.h"
#include "gui/widgets/ShortcutSettingsWidget.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLibraryInfo>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTranslator>

class ClientConfigDialogTests : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void initTestCase()
  {
    if (qEnvironmentVariableIsSet("SHORTCUT_TRANSLATION")) {
      QVERIFY(m_translation.load(qEnvironmentVariable("SHORTCUT_TRANSLATION")));
      qApp->installTranslator(&m_translation);
      QVERIFY(m_qtTranslation.load(QStringLiteral("qtbase_zh_CN"), QLibraryInfo::path(QLibraryInfo::TranslationsPath)));
      qApp->installTranslator(&m_qtTranslation);
    }
    deskflow::gui::applyApplicationTheme();
    QVERIFY(m_temp.isValid());
    Settings::setSettingsFile(m_temp.filePath(QStringLiteral("test.conf")));
  }
  void init()
  {
    Settings::setValue(Settings::Client::ShortcutTranslation, false);
    Settings::setValue(Settings::Client::ShortcutHabit, QStringLiteral("windows"));
    Settings::setValue(Settings::Client::ShortcutDisabledKeys, QStringList());
    Settings::setValue(
        Settings::Client::ShortcutExcludedApps, Settings::defaultValue(Settings::Client::ShortcutExcludedApps)
    );
  }
  void missingSettingAndRestoreDefaultsStayOff()
  {
    // An existing installation has no shortcut opt-in. Opening and saving its settings must not enable it.
    const auto previous = Settings::settingsFile();
    const auto cleanFile = m_temp.filePath(QStringLiteral("without-shortcut-opt-in.conf"));
    Settings::setSettingsFile(cleanFile);
    QVERIFY(!Settings::defaultValue(Settings::Client::ShortcutTranslation).toBool());
    QVERIFY(!Settings::value(Settings::Client::ShortcutTranslation).toBool());
    {
      ShortcutSettingsWidget widget;
      auto enabled = widget.findChild<QCheckBox *>(QStringLiteral("shortcutEnabled"));
      auto mac = widget.findChild<QRadioButton *>(QStringLiteral("shortcutMacHabit"));
      QVERIFY(enabled && mac);
      QVERIFY(!enabled->isChecked());
      // Choosing a habit alone is not consent to enable the experimental translator.
      mac->setChecked(true);
      widget.save();
      Settings::save();
    }
    Settings::setSettingsFile(previous);
    Settings::setSettingsFile(cleanFile);
    QVERIFY(!Settings::value(Settings::Client::ShortcutTranslation).toBool());
    {
      ShortcutSettingsWidget widget;
      auto enabled = widget.findChild<QCheckBox *>(QStringLiteral("shortcutEnabled"));
      QVERIFY(enabled && !enabled->isChecked());
      enabled->setChecked(true);
      widget.save();
      QVERIFY(Settings::value(Settings::Client::ShortcutTranslation).toBool());
      widget.load(true);
      QVERIFY(!enabled->isChecked());
      widget.save();
      Settings::save();
      QVERIFY(!Settings::value(Settings::Client::ShortcutTranslation).toBool());
    }
    Settings::setSettingsFile(previous);
  }
  void defaultAndPersistedRules()
  {
    ShortcutSettingsWidget widget;
    QVERIFY(!widget.isModified());
    QSignalSpy edits(&widget, &ShortcutSettingsWidget::edited);
    auto enabled = widget.findChild<QCheckBox *>(QStringLiteral("shortcutEnabled"));
    auto mac = widget.findChild<QRadioButton *>(QStringLiteral("shortcutMacHabit"));
    auto copy = widget.findChild<QCheckBox *>(QStringLiteral("shortcutRule_c"));
    auto excluded = widget.findChild<QLineEdit *>(QStringLiteral("shortcutExcludedApps"));
    QVERIFY(enabled && mac && copy && excluded);
    enabled->setChecked(true);
    mac->setChecked(true);
    copy->setChecked(false);
    excluded->setText(QStringLiteral("WindowsTerminal.exe; mstsc.exe; game.exe"));
    QVERIFY(widget.isModified());
    QVERIFY(edits.count() > 0);
    widget.save();
    Settings::save();
    QCOMPARE(Settings::value(Settings::Client::ShortcutHabit).toString(), QStringLiteral("mac"));
    QVERIFY(Settings::validKeys().contains(Settings::Client::ShortcutTranslation));
    QVERIFY(Settings::value(Settings::Client::ShortcutDisabledKeys).toStringList().contains(QStringLiteral("c")));
    ShortcutSettingsWidget restored;
    QVERIFY(!restored.isModified());
    QVERIFY(restored.findChild<QCheckBox *>(QStringLiteral("shortcutEnabled"))->isChecked());
    QVERIFY(restored.findChild<QRadioButton *>(QStringLiteral("shortcutMacHabit"))->isChecked());
    QVERIFY(!restored.findChild<QCheckBox *>(QStringLiteral("shortcutRule_c"))->isChecked());
    QVERIFY(restored.findChild<QLineEdit *>(QStringLiteral("shortcutExcludedApps"))->text().contains("game.exe"));
    restored.load(true);
    QVERIFY(!restored.isModified(true));
    QVERIFY(restored.isModified());
  }
  void appSwitchRulePersistsWithoutEnablingTranslator()
  {
    ShortcutSettingsWidget widget;
    auto rule = widget.findChild<QCheckBox *>(QStringLiteral("shortcutRule_tab"));
    auto enabled = widget.findChild<QCheckBox *>(QStringLiteral("shortcutEnabled"));
    QVERIFY(rule && enabled);
    QVERIFY(rule->isChecked());
    QVERIFY(!enabled->isChecked());
    rule->setChecked(false);
    widget.save();
    Settings::save();
    QCOMPARE(Settings::value(Settings::Client::ShortcutDisabledKeys).toStringList(), QStringList{"tab"});
    QVERIFY(!Settings::value(Settings::Client::ShortcutTranslation).toBool());
    ShortcutSettingsWidget restored;
    QVERIFY(!restored.findChild<QCheckBox *>(QStringLiteral("shortcutRule_tab"))->isChecked());
    QVERIFY(!restored.isModified());
    restored.load(true);
    QVERIFY(restored.findChild<QCheckBox *>(QStringLiteral("shortcutRule_tab"))->isChecked());
    QVERIFY(!restored.findChild<QCheckBox *>(QStringLiteral("shortcutEnabled"))->isChecked());
  }
  void dialogCancelResetAndSave()
  {
    ClientConfigDialog dialog;
    auto box = dialog.findChild<QDialogButtonBox *>();
    auto mac = dialog.findChild<QRadioButton *>(QStringLiteral("shortcutMacHabit"));
    QVERIFY(box && mac);
    mac->setChecked(true);
    QVERIFY(box->button(QDialogButtonBox::Save)->isEnabled());
    box->button(QDialogButtonBox::Reset)->click();
    QVERIFY(!mac->isChecked());
    mac->setChecked(true);
    box->button(QDialogButtonBox::Cancel)->click();
    QCOMPARE(Settings::value(Settings::Client::ShortcutHabit).toString(), QStringLiteral("windows"));
    ClientConfigDialog saveDialog;
    saveDialog.findChild<QRadioButton *>(QStringLiteral("shortcutMacHabit"))->setChecked(true);
    saveDialog.findChild<QDialogButtonBox *>()->button(QDialogButtonBox::Save)->click();
    QCOMPARE(saveDialog.result(), static_cast<int>(QDialog::Accepted));
    QCOMPARE(Settings::value(Settings::Client::ShortcutHabit).toString(), QStringLiteral("mac"));
  }
  void scrollAndFooterRemainUsable()
  {
    ClientConfigDialog dialog;
    dialog.resize(720, 560);
    dialog.show();
    QCoreApplication::processEvents();
    auto scroll = dialog.findChild<QScrollArea *>();
    auto box = dialog.findChild<QDialogButtonBox *>();
    QVERIFY(scroll && box);
    QVERIFY(scroll->verticalScrollBar()->maximum() > 0);
    QCOMPARE(scroll->horizontalScrollBar()->maximum(), 0);
    QVERIFY(box->isVisible());
    QVERIFY(box->geometry().height() > 0);
    auto shortcuts = dialog.findChild<ShortcutSettingsWidget *>();
    QVERIFY(shortcuts && shortcuts->height() > 100);
    if (qEnvironmentVariableIsSet("SHORTCUT_SCREENSHOT"))
      QVERIFY(dialog.grab().save(qEnvironmentVariable("SHORTCUT_SCREENSHOT")));
  }

private:
  QTranslator m_translation;
  QTranslator m_qtTranslation;
  QTemporaryDir m_temp;
};

QTEST_MAIN(ClientConfigDialogTests)
#include "ClientConfigDialogTests.moc"
