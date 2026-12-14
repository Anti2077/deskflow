/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "common/Settings.h"
#include "gui/Logger.h"
#include "gui/Theme.h"
#include "gui/widgets/LogDock.h"
#include "gui/widgets/LogWidget.h"

#include <QApplication>
#include <QMainWindow>
#include <QPlainTextEdit>
#include <QTemporaryDir>
#include <QTest>
#include <QTextDocument>

using deskflow::gui::Logger;

class LogWidgetTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase()
  {
    QVERIFY(m_settings.isValid());
    Settings::setSettingsFile(m_settings.filePath("settings.ini"));
    Settings::setStateFile(m_settings.filePath("state.ini"));
  }

  void loggingDuringDocumentChangeIsDeferred()
  {
    LogWidget widget;
    auto *editor = widget.findChild<QPlainTextEdit *>();
    QVERIFY(editor);
    bool emitted = false;
    bool reentered = false;
    connect(editor->document(), &QTextDocument::contentsChange, &widget, [&] {
      if (emitted)
        return;
      emitted = true;
      Logger::instance()->handleMessage(QtWarningMsg, {}, "layout-warning-marker");
      reentered = editor->toPlainText().contains("layout-warning-marker");
    });

    widget.appendLine("first-line");
    QVERIFY(emitted);
    QVERIFY(!reentered);
    QTRY_VERIFY(editor->toPlainText().contains("layout-warning-marker"));
    QCOMPARE(editor->document()->blockCount(), 2);
  }

  void queuedLogsAreDroppedWhenWidgetIsDestroyed()
  {
    auto *widget = new LogWidget;
    Logger::instance()->handleMessage(QtWarningMsg, {}, "deleted-widget-marker");
    delete widget;
    LogWidget replacement;
    QCoreApplication::sendPostedEvents(nullptr, QEvent::MetaCall);
    QCOMPARE(replacement.findChild<QPlainTextEdit *>()->toPlainText(), QString());
  }

  void themedDockStartupAndFontChanges()
  {
    deskflow::gui::applyApplicationTheme();
    QMainWindow window;
    auto *dock = new LogDock(&window);
    window.addDockWidget(Qt::BottomDockWidgetArea, dock);
    window.resize(800, 600);
    window.show();
    QTest::qWait(50);
    auto *editor = dock->findChild<QPlainTextEdit *>();
    QVERIFY(editor);
    QVERIFY(dock->isVisible());
    for (int i = 0; i < 20; ++i) {
      auto font = editor->font();
      font.setPointSize(10 + i % 4);
      editor->setFont(font);
      Logger::instance()->handleMessage(QtWarningMsg, {}, QString("startup-marker-%1").arg(i));
      QCoreApplication::processEvents();
    }
    QTRY_VERIFY(editor->toPlainText().contains("startup-marker-19"));
    QCOMPARE(editor->document()->blockCount(), 20);
    dock->hide();
    dock->show();
    QCoreApplication::processEvents();
    QVERIFY(dock->isVisible());
    qApp->setStyleSheet({});
  }

private:
  QTemporaryDir m_settings;
};

QTEST_MAIN(LogWidgetTests)
#include "LogWidgetTests.moc"
