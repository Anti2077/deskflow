/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "common/DisplayTopology.h"
#include "common/Settings.h"
#include "gui/ComputerSetupModel.h"
#include "gui/config/Computer.h"
#include "gui/config/DisplayLayout.h"
#include "gui/config/ServerConfig.h"
#include "gui/widgets/ComputerSetupView.h"
#include "server/Config.h"
#include <QGraphicsItem>
#include <QGraphicsScene>
#include <QImage>
#include <QPainter>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <sstream>

using namespace deskflow;
using namespace deskflow::gui;

class DisplayLayoutTests : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void initTestCase()
  {
    QVERIFY(m_temp.isValid());
    qputenv("XDG_CONFIG_HOME", m_temp.filePath("config").toUtf8());
    qputenv("XDG_STATE_HOME", m_temp.filePath("state").toUtf8());
    Settings::setSettingsFile(m_temp.filePath("test.conf"));
    Settings::setStateFile(m_temp.filePath("test.state"));
  }
  void negativeOriginPortraitRoundTrip()
  {
    const DisplayList displays{
        {"Portrait", QRectF(-1080, -300, 1080, 1920), false}, {"Retina", QRectF(0, 0, 2560, 1440), true}
    };
    DisplayList decoded;
    QVERIFY(decodeDisplays(encodeDisplays(displays), decoded));
    QCOMPARE(decoded, displays);
    QCOMPARE(displayBounds(displays), QRectF(-1080, -300, 3640, 1920));
  }
  void rejectsInvalidPeerTopology()
  {
    DisplayList displays{{"valid", QRectF(0, 0, 1920, 1080), true}};
    const auto original = displays;
    for (const auto &bytes :
         {QByteArray("[]"), QByteArray("{}"), QByteArray("[{}]"),
          QByteArray("[{\"name\":\"bad\",\"x\":0,\"y\":0,\"w\":-1,\"h\":100}]"), QByteArray(65537, 'a')}) {
      QVERIFY(!decodeDisplays(bytes, displays));
      QCOMPARE(displays, original);
    }
  }
  void partialEdgesUseRealDestinationCoordinates()
  {
    LayoutComputer a{"a", QRectF(0, 0, 1920, 1080), {QRectF(0, 0, 1920, 1080)}};
    LayoutComputer b{"b", QRectF(1920, 540, 1080, 1920), {QRectF(1920, 540, 1080, 1920)}};
    QCOMPARE(displayLinks(a, {a, b}), QStringList{"\t\tright(50.000000,100.000000) = b(0.000000,28.125000)"});
    QCOMPARE(displayLinks(b, {a, b}), QStringList{"\t\tleft(0.000000,28.125000) = a(50.000000,100.000000)"});
    Settings::setValue(Settings::Computer::Name.arg("a"), "a");
    Settings::setValue(Settings::Computer::Name.arg("b"), "b");
    std::stringstream text;
    text << "section: links\n a:\n";
    text << displayLinks(a, {a, b}).join("\n").toStdString() << "\n b:\n";
    text << displayLinks(b, {a, b}).join("\n").toStdString() << "\nend\n";
    deskflow::server::Config config(nullptr);
    text >> config;
    float destination = 0;
    QCOMPARE(config.getNeighbor("a", Direction::Right, 0.25f, &destination), std::string());
    QCOMPARE(config.getNeighbor("a", Direction::Right, 0.75f, &destination), std::string("b"));
    QVERIFY(std::abs(destination - 0.140625f) < 0.000001);
  }
  void noLinkThroughEmptyDesktopRegion()
  {
    LayoutComputer a{"a", QRectF(-1920, 0, 3840, 2160), {QRectF(-1920, 0, 1920, 1080), QRectF(0, 1080, 1920, 1080)}};
    LayoutComputer b{"b", QRectF(1920, 0, 1920, 2160), {QRectF(1920, 0, 1920, 2160)}};
    QCOMPARE(displayLinks(a, {a, b}), QStringList{"\t\tright(50.000000,100.000000) = b(50.000000,100.000000)"});
    b.bounds.translate(1, 0);
    b.displays[0].translate(1, 0);
    QVERIFY(displayLinks(a, {a, b}).isEmpty());
  }
  void mirrorRectanglesDoNotDuplicateLinks()
  {
    LayoutComputer a{"a", QRectF(0, 0, 100, 100), {QRectF(0, 0, 100, 100), QRectF(0, 0, 100, 100)}};
    LayoutComputer b{"b", QRectF(100, 0, 100, 100), {QRectF(100, 0, 100, 100)}};
    QCOMPARE(displayLinks(a, {a, b}).size(), 1);
  }
  void snapAndOverlap()
  {
    QCOMPARE(snapDesktop(QRectF(1950, 20, 1080, 1920), {QRectF(0, 0, 1920, 1080)}, 40), QPointF(1920, 0));
    QVERIFY(!layoutOverlaps({{"a", QRectF(0, 0, 1920, 1080), {}}, {"b", QRectF(1920, 0, 1080, 1920), {}}}));
    QVERIFY(layoutOverlaps({{"a", QRectF(0, 0, 1920, 1080), {}}, {"b", QRectF(1919, 0, 1080, 1920), {}}}));
  }
  void persistedAndDraggedComputerKeepsTopology()
  {
    Computer computer("test");
    computer.setDisplays({{"portrait", QRectF(-1440, 0, 1440, 2560), false}, {"main", QRectF(0, 0, 2560, 1440), true}});
    computer.setLayoutPosition(QPointF(-2000, 350));
    computer.saveSettings(Settings::proxy());
    Computer reloaded;
    reloaded.loadSettings(Settings::proxy());
    QCOMPARE(reloaded.displays(), computer.displays());
    QCOMPARE(reloaded.layoutPosition(), computer.layoutPosition());
    QVERIFY(reloaded.hasLayoutPosition());
    QByteArray bytes;
    QDataStream out(&bytes, QIODevice::WriteOnly);
    out << computer;
    Computer dragged;
    QDataStream in(&bytes, QIODevice::ReadOnly);
    in >> dragged;
    QCOMPARE(dragged, computer);
  }
  void legacyExportIsUnchangedUntilCanvasEdit()
  {
    Settings::proxy().beginGroup("internalConfig");
    Settings::proxy().remove("");
    Settings::proxy().endGroup();
    ServerConfig config;
    ComputerList computers(5);
    computers.resize(15);
    computers[6] = Computer("one");
    computers[7] = Computer("two");
    computers[6].saveSettings(Settings::proxy());
    // Exercise legacy serialization through a persisted grid.
    auto &settings = Settings::proxy();
    settings.beginGroup("internalConfig");
    settings.beginWriteArray("screens");
    for (int i = 0; i < computers.size(); ++i) {
      settings.setArrayIndex(i);
      computers[i].saveSettings(settings);
    }
    settings.endArray();
    settings.endGroup();
    ServerConfig legacy;
    QString text;
    QTextStream stream(&text);
    stream << legacy;
    QVERIFY(text.contains("right = two"));
    QVERIFY(text.contains("left = one"));
    QVERIFY(!legacy.usesCanvas());
  }
  void canvasConfigRoundTrip()
  {
    auto &settings = Settings::proxy();
    settings.beginGroup("internalConfig");
    settings.remove("");
    settings.setValue("displayCanvas", true);
    settings.beginWriteArray("screens");
    for (int i = 0; i < 15; ++i) {
      Computer computer;
      if (i == 6 || i == 7) {
        computer.setName(i == 6 ? "left" : "right");
        computer.setDisplays({{"monitor", QRectF(0, 0, 1920, 1080), true}});
        computer.setLayoutPosition(i == 6 ? QPointF(-1920, 0) : QPointF(0, 540));
      }
      settings.setArrayIndex(i);
      computer.saveSettings(settings);
    }
    settings.endArray();
    settings.endGroup();
    ServerConfig config;
    QVERIFY(config.usesCanvas());
    QString text;
    QTextStream stream(&text);
    stream << config;
    QVERIFY(text.contains("right(50.000000,100.000000) = right(0.000000,50.000000)"));
    config.commit();
    ServerConfig reloaded;
    QVERIFY(reloaded == config);
  }

  void canvasKeyboardEditAndRemoval()
  {
    ComputerList computers(5);
    computers.resize(15);
    computers[6] = Computer("MacBook");
    computers[6].markAsServer();
    computers[6].setDisplays(
        {{"Built-in", QRectF(0, 0, 2560, 1600), true}, {"Portrait", QRectF(-1440, 0, 1440, 2560), false}}
    );
    computers[6].setLayoutPosition(QPointF(0, 0));
    computers[7] = Computer("Windows");
    computers[7].setDisplays({{"Main", QRectF(0, 0, 1920, 1080), true}});
    computers[7].setLayoutPosition(QPointF(4000, 700));
    ComputerSetupModel model(computers, 5, 3);
    ComputerSetupView view(nullptr);
    view.resize(1100, 700);
    view.setModel(&model);
    view.show();
    QVERIFY(view.isLayoutValid());
    for (auto *item : view.scene()->items())
      if (item->data(0).toInt() == 7)
        item->setSelected(true);
    QSignalSpy edited(&view, &ComputerSetupView::layoutEdited);
    QTest::keyClick(&view, Qt::Key_Right);
    QCOMPARE(computers[7].layoutPosition(), QPointF(4010, 700));
    QCOMPARE(edited.count(), 1);
    auto *movingItem = view.scene()->items().first();
    for (auto *item : view.scene()->items())
      if (item->data(0).toInt() == 7)
        movingItem = item;
    const auto from = view.mapFromScene(movingItem->sceneBoundingRect().center());
    const auto to = from + QPoint(8, 0);
    QTest::mousePress(view.viewport(), Qt::LeftButton, Qt::NoModifier, from);
    QTest::mouseMove(view.viewport(), to);
    QTest::mouseRelease(view.viewport(), Qt::LeftButton, Qt::NoModifier, to);
    QCOMPARE(computers[7].layoutPosition().x(), 4000.0);
    QVERIFY(view.isLayoutValid());
    // Re-select after the scene rebuild, then delete and verify the other
    // computer keeps its saved position and per-display metadata.
    for (auto *item : view.scene()->items())
      if (item->data(0).toInt() == 7)
        item->setSelected(true);
    if (const auto directory = qEnvironmentVariable("DESKFLOW_PREVIEW_DIR"); !directory.isEmpty()) {
      QDir().mkpath(directory);
      QVERIFY(view.grab().save(directory + "/display-layout.png"));
    }
    QTest::keyClick(&view, Qt::Key_Delete);
    QVERIFY(computers[7].isNull());
    QCOMPARE(computers[6].displays().size(), 2);
    QCOMPARE(computers[6].layoutPosition(), QPointF(0, 0));
  }

private:
  QTemporaryDir m_temp;
};
QTEST_MAIN(DisplayLayoutTests)
#include "DisplayLayoutTests.moc"
