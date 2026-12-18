/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */
#include "client/ShortcutTranslator.h"

#include <QTest>
#include <algorithm>
#include <map>
#include <random>

using Translator = deskflow::ShortcutTranslator;
using Type = Translator::Type;

// Model the receiver's pressed state, including the 9-bit button constraint.
struct Receiver
{
  std::map<KeyButton, KeyID> down;
  Translator::Events history;
  void receive(const Translator::Events &events)
  {
    for (const auto &event : events) {
      QVERIFY(event.button > 0 && event.button < 0x200);
      if (event.type == Type::Down) {
        QVERIFY(!down.contains(event.button));
        down.emplace(event.button, event.key);
      } else {
        QVERIFY(down.contains(event.button));
        QCOMPARE(down.at(event.button), event.key);
        if (event.type == Type::Up)
          down.erase(event.button);
      }
      history.push_back(event);
    }
  }
  bool held(KeyID id) const
  {
    return std::any_of(down.begin(), down.end(), [id](auto entry) { return entry.second == id; });
  }
};

class ShortcutTranslatorTests : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void commonRules_data()
  {
    QTest::addColumn<int>("key");
    for (char key : std::string("acxvzs fptw"))
      if (key != ' ')
        QTest::newRow(QString(QChar(key)).toUtf8()) << static_cast<int>(key);
  }
  void commonRules()
  {
    QFETCH(int, key);
    Translator t(Translator::Habit::Mac);
    Receiver r;
    r.receive(t.key(Type::Down, kKeySuper_L, KeyModifierSuper, 54));
    QVERIFY(r.down.empty());
    r.receive(t.key(Type::Down, key, KeyModifierSuper, 55, 1, "en"));
    QVERIFY(r.held(kKeyControl_L));
    QVERIFY(!r.held(kKeySuper_L));
    QCOMPARE(r.history.back().mask, KeyModifierControl);
    QCOMPARE(r.history.back().language, std::string("en"));
    r.receive(t.key(Type::Up, key, KeyModifierSuper, 55));
    r.receive(t.key(Type::Up, kKeySuper_L, 0, 54));
    QVERIFY(r.down.empty());
    for (auto event : r.history)
      QVERIFY(event.key != kKeySuper_L && event.key != kKeySuper_R);
  }
  void windowsHabitAndRawControl()
  {
    for (auto habit : {Translator::Habit::Windows, Translator::Habit::Mac}) {
      Translator t(habit);
      Receiver r;
      r.receive(t.key(Type::Down, kKeyControl_R, KeyModifierControl, 200));
      r.receive(t.key(Type::Down, 'c', KeyModifierControl, 1));
      QCOMPARE(r.history.back().mask, KeyModifierControl);
      QVERIFY(r.held(kKeyControl_R));
      r.receive(t.reset());
      QVERIFY(r.down.empty());
    }
    Translator windows;
    const auto events = windows.key(Type::Down, kKeySuper_R, KeyModifierSuper, 123);
    QCOMPARE(events.size(), size_t(1));
    QCOMPARE(events.front().key, kKeySuper_R);
  }
  void disabledAndUnknownCombinations()
  {
    for (auto key : {'c', 'q'}) {
      Translator t(Translator::Habit::Mac, {'c'});
      Receiver r;
      r.receive(t.key(Type::Down, kKeySuper_R, KeyModifierSuper, 1));
      r.receive(t.key(Type::Down, key, KeyModifierSuper, 2));
      QVERIFY(r.held(kKeySuper_R));
      QVERIFY(!r.held(kKeyControl_L));
      QCOMPARE(r.history.back().mask, KeyModifierSuper);
      r.receive(t.reset());
      QVERIFY(r.down.empty());
    }
  }
  void applicationExceptionIsLockedUntilKeyUp()
  {
    Translator t(Translator::Habit::Mac);
    Receiver r;
    r.receive(t.key(Type::Down, kKeySuper_L, KeyModifierSuper, 1));
    r.receive(t.key(Type::Down, 'c', KeyModifierSuper, 2, 1, "en", false));
    QCOMPARE(r.history.back().mask, KeyModifierSuper);
    // Changing app between down and repeat cannot remap an already-held key.
    r.receive(t.key(Type::Repeat, 'c', KeyModifierSuper, 2, 2, "en", true));
    QCOMPARE(r.history.back().mask, KeyModifierSuper);
    r.receive(t.key(Type::Up, 'c', KeyModifierSuper, 2));
    r.receive(t.key(Type::Down, 'c', KeyModifierSuper, 2, 1, "en", true));
    QCOMPARE(r.history.back().mask, KeyModifierControl);
    r.receive(t.reset());
    QVERIFY(r.down.empty());
  }
  void standaloneCommand()
  {
    Translator t(Translator::Habit::Mac);
    Receiver r;
    r.receive(t.key(Type::Down, kKeySuper_L, KeyModifierSuper, 1));
    r.receive(t.key(Type::Up, kKeySuper_L, 0, 1));
    QCOMPARE(r.history.size(), size_t(2));
    QCOMPARE(r.history.front().key, kKeySuper_L);
    QVERIFY(r.down.empty());
  }
  void repeatAndSequentialChords()
  {
    Translator t(Translator::Habit::Mac);
    Receiver r;
    r.receive(t.key(Type::Down, kKeySuper_L, KeyModifierSuper, 1));
    r.receive(t.key(Type::Down, 'C', KeyModifierSuper, 2, 1, "zh"));
    const auto outputButton = r.history.back().button;
    r.receive(t.key(Type::Repeat, 'c', KeyModifierSuper, 2, 4, "en"));
    QCOMPARE(r.history.back().key, KeyID('C'));
    QCOMPARE(r.history.back().button, outputButton);
    QCOMPARE(r.history.back().count, 4);
    QCOMPARE(r.history.back().language, std::string("zh"));
    r.receive(t.key(Type::Down, 'c', KeyModifierSuper, 2));
    QVERIFY(r.history.back().type == Type::Repeat);
    r.receive(t.key(Type::Up, 'c', KeyModifierSuper, 2));
    r.receive(t.key(Type::Down, 'v', KeyModifierSuper, 3));
    QCOMPARE(r.history.back().mask, KeyModifierControl);
    r.receive(t.key(Type::Up, kKeySuper_L, 0, 1));
    QVERIFY(!r.held(kKeyControl_L));
    r.receive(t.key(Type::Up, 'v', 0, 3));
    QVERIFY(r.down.empty());
  }
  void physicalControlDoesNotReleaseEarly()
  {
    Translator t(Translator::Habit::Mac);
    Receiver r;
    r.receive(t.key(Type::Down, kKeySuper_L, KeyModifierSuper, 1));
    r.receive(t.key(Type::Down, 'c', KeyModifierSuper, 2));
    r.receive(t.key(Type::Up, 'c', KeyModifierSuper, 2));
    r.receive(t.key(Type::Down, kKeyControl_R, KeyModifierSuper | KeyModifierControl, 3));
    QVERIFY(r.held(kKeyControl_R));
    r.receive(t.key(Type::Up, kKeySuper_L, KeyModifierControl, 1));
    QVERIFY(r.held(kKeyControl_R));
    r.receive(t.key(Type::Down, 'c', KeyModifierControl, 2));
    QCOMPARE(r.history.back().mask, KeyModifierControl);
    r.receive(t.reset());
    QVERIFY(r.down.empty());
  }
  void twoCommandsAndEitherReleaseOrder()
  {
    Translator t(Translator::Habit::Mac);
    Receiver r;
    r.receive(t.key(Type::Down, kKeySuper_L, KeyModifierSuper, 1));
    r.receive(t.key(Type::Down, kKeySuper_R, KeyModifierSuper, 2));
    r.receive(t.key(Type::Down, 's', KeyModifierSuper, 3));
    r.receive(t.key(Type::Up, kKeySuper_L, KeyModifierSuper, 1));
    QVERIFY(r.held(kKeyControl_L));
    r.receive(t.key(Type::Up, kKeySuper_R, 0, 2));
    QVERIFY(!r.held(kKeyControl_L));
    r.receive(t.key(Type::Up, 's', 0, 3));
    QVERIFY(r.down.empty());
  }
  void shiftAndAltGrRemainRaw()
  {
    for (auto extra : {KeyModifierShift, KeyModifierAltGr}) {
      Translator t(Translator::Habit::Mac);
      Receiver r;
      r.receive(t.key(Type::Down, kKeySuper_L, KeyModifierSuper, 1));
      r.receive(t.key(Type::Down, extra == KeyModifierShift ? kKeyShift_R : kKeyAltGr, KeyModifierSuper | extra, 2));
      r.receive(t.key(Type::Down, 'z', KeyModifierSuper | extra, 3));
      QCOMPARE(r.history.back().mask, KeyModifierSuper | extra);
      r.receive(t.reset());
      QVERIFY(r.down.empty());
    }
  }
  void pointerAndUnknownAfterMappedChord()
  {
    Translator t(Translator::Habit::Mac);
    Receiver r;
    r.receive(t.key(Type::Down, kKeySuper_L, KeyModifierSuper, 1));
    r.receive(t.key(Type::Down, 'c', KeyModifierSuper, 2));
    r.receive(t.key(Type::Up, 'c', KeyModifierSuper, 2));
    r.receive(t.pointer());
    QVERIFY(r.held(kKeySuper_L));
    QVERIFY(!r.held(kKeyControl_L));
    r.receive(t.key(Type::Down, 'v', KeyModifierSuper, 2));
    QVERIFY(!r.held(kKeySuper_L));
    QVERIFY(r.held(kKeyControl_L));
    r.receive(t.key(Type::Up, 'v', KeyModifierSuper, 2));
    r.receive(t.key(Type::Down, 'q', KeyModifierSuper, 2));
    QCOMPARE(r.history.back().mask, KeyModifierSuper);
    r.receive(t.reset());
    QVERIFY(r.down.empty());
  }
  void resetDropsLateEventsAndBlocksInheritedChord()
  {
    Translator t(Translator::Habit::Mac);
    Receiver r;
    r.receive(t.key(Type::Down, kKeySuper_L, KeyModifierSuper, 1));
    r.receive(t.key(Type::Down, 'c', KeyModifierSuper, 2));
    r.receive(t.reset());
    QVERIFY(r.down.empty());
    QVERIFY(t.reset().empty());
    QVERIFY(t.key(Type::Repeat, 'c', KeyModifierSuper, 2).empty());
    QVERIFY(t.key(Type::Up, kKeySuper_L, 0, 1).empty());
    t.enter(KeyModifierSuper);
    QVERIFY(t.key(Type::Down, 'c', KeyModifierSuper, 2).empty());
    QVERIFY(t.key(Type::Up, 'c', KeyModifierSuper, 2).empty());
    QVERIFY(t.key(Type::Up, kKeySuper_L, 0, 1).empty());
    r.receive(t.key(Type::Down, 'a', 0, 2));
    QCOMPARE(r.history.back().mask, KeyModifierMask(0));
    r.receive(t.reset());
    QVERIFY(r.down.empty());
  }
  void newlyHeldModifiersAlsoWaitForReleaseAfterEntry()
  {
    Translator t(Translator::Habit::Mac);
    t.enter(KeyModifierSuper);
    QVERIFY(t.key(Type::Down, kKeyShift_L, KeyModifierSuper | KeyModifierShift, 3).empty());
    QVERIFY(t.key(Type::Up, kKeySuper_L, KeyModifierShift, 1).empty());
    QVERIFY(t.key(Type::Down, 'a', KeyModifierShift, 2).empty());
    QVERIFY(t.key(Type::Up, kKeyShift_L, 0, 3).empty());
    auto fresh = t.key(Type::Down, 'c', 0, 4);
    QCOMPARE(fresh.size(), size_t(1));
    QCOMPARE(fresh.back().mask, KeyModifierMask(0));
  }
  void appSwitcherHoldsAltUntilEitherCommandRelease_data()
  {
    QTest::addColumn<bool>("right");
    QTest::addColumn<bool>("commandFirst");
    QTest::newRow("left-tab-first") << false << false;
    QTest::newRow("left-command-first") << false << true;
    QTest::newRow("right-tab-first") << true << false;
    QTest::newRow("right-command-first") << true << true;
  }
  void appSwitcherHoldsAltUntilEitherCommandRelease()
  {
    QFETCH(bool, right);
    QFETCH(bool, commandFirst);
    Translator t(Translator::Habit::Mac);
    Receiver r;
    const auto command = right ? kKeySuper_R : kKeySuper_L;
    r.receive(t.key(Type::Down, command, KeyModifierSuper, 1));
    r.receive(t.key(Type::Down, kKeyTab, KeyModifierSuper, 2));
    QVERIFY(r.held(kKeyAlt_L));
    QCOMPARE(r.history.back().mask, KeyModifierAlt);
    const auto tabButton = r.history.back().button;
    r.receive(t.key(Type::Repeat, kKeyTab, KeyModifierSuper, 2, 3));
    QCOMPARE(r.history.back().count, 3);
    QCOMPARE(r.history.back().button, tabButton);
    r.receive(
        t.key(Type::Up, commandFirst ? command : kKeyTab, commandFirst ? 0 : KeyModifierSuper, commandFirst ? 1 : 2)
    );
    QCOMPARE(r.held(kKeyAlt_L), !commandFirst);
    r.receive(t.key(Type::Up, commandFirst ? kKeyTab : command, 0, commandFirst ? 2 : 1));
    QVERIFY(r.down.empty());
    for (const auto &event : r.history)
      QVERIFY(event.key != kKeySuper_L && event.key != kKeySuper_R && event.key != kKeyControl_L);
  }
  void appSwitcherSurvivesFocusAndPointerChangesAndReverses()
  {
    Translator t(Translator::Habit::Mac);
    Receiver r;
    r.receive(t.key(Type::Down, kKeySuper_L, KeyModifierSuper, 1));
    r.receive(t.key(Type::Down, kKeyTab, KeyModifierSuper, 2));
    r.receive(t.key(Type::Up, kKeyTab, KeyModifierSuper, 2));
    QVERIFY(t.pointer().empty());
    r.receive(t.key(Type::Down, kKeyShift_R, KeyModifierSuper | KeyModifierShift, 3));
    r.receive(t.key(Type::Down, kKeyTab, KeyModifierSuper | KeyModifierShift, 2, 1, "en", false));
    QCOMPARE(r.history.back().mask, KeyModifierAlt | KeyModifierShift);
    r.receive(t.key(Type::Up, kKeyTab, KeyModifierSuper | KeyModifierShift, 2));
    r.receive(t.key(Type::Up, kKeyShift_R, KeyModifierSuper, 3));
    r.receive(t.key(Type::Down, kKeyTab, KeyModifierSuper, 2, 1, "en", false));
    QCOMPARE(r.history.back().mask, KeyModifierAlt);
    r.receive(t.reset());
    QVERIFY(r.down.empty());
    QVERIFY(t.key(Type::Repeat, kKeyTab, KeyModifierSuper, 2).empty());
    QVERIFY(t.key(Type::Up, kKeySuper_L, 0, 1).empty());
  }
  void appSwitcherExcludedDisabledAndWindowsHabitRemainRaw()
  {
    for (int mode = 0; mode < 3; ++mode) {
      Translator t(
          mode == 0 ? Translator::Habit::Windows : Translator::Habit::Mac,
          mode == 1 ? std::set<KeyID>{kKeyTab} : std::set<KeyID>{}
      );
      Receiver r;
      r.receive(t.key(Type::Down, kKeySuper_L, KeyModifierSuper, 1));
      r.receive(t.key(Type::Down, kKeyTab, KeyModifierSuper, 2, 1, "en", mode != 2));
      QCOMPARE(r.history.back().mask, KeyModifierSuper);
      QVERIFY(!r.held(kKeyAlt_L));
      r.receive(t.reset());
      QVERIFY(r.down.empty());
    }
  }
  void appSwitcherReverseFirstAndEditingTransitions()
  {
    Translator t(Translator::Habit::Mac);
    Receiver r;
    r.receive(t.key(Type::Down, kKeyShift_L, KeyModifierShift, 3));
    r.receive(t.key(Type::Down, kKeySuper_R, KeyModifierSuper | KeyModifierShift, 1));
    r.receive(t.key(Type::Down, kKeyTab, KeyModifierSuper | KeyModifierShift, 2));
    QCOMPARE(r.history.back().mask, KeyModifierAlt | KeyModifierShift);
    r.receive(t.key(Type::Up, kKeyTab, KeyModifierSuper | KeyModifierShift, 2));
    r.receive(t.key(Type::Up, kKeyShift_L, KeyModifierSuper, 3));
    r.receive(t.key(Type::Down, 'c', KeyModifierSuper, 2));
    QCOMPARE(r.history.back().mask, KeyModifierControl);
    QVERIFY(!r.held(kKeyAlt_L));
    r.receive(t.key(Type::Up, 'c', KeyModifierSuper, 2));
    r.receive(t.key(Type::Down, kKeyTab, KeyModifierSuper, 2));
    QCOMPARE(r.history.back().mask, KeyModifierAlt);
    QVERIFY(!r.held(kKeyControl_L));
    r.receive(t.reset());
    QVERIFY(r.down.empty());
  }
  void appSwitcherPhysicalAltAndTwoCommands()
  {
    Translator t(Translator::Habit::Mac);
    Receiver r;
    r.receive(t.key(Type::Down, kKeySuper_L, KeyModifierSuper, 1));
    r.receive(t.key(Type::Down, kKeySuper_R, KeyModifierSuper, 2));
    r.receive(t.key(Type::Down, kKeyTab, KeyModifierSuper, 3));
    r.receive(t.key(Type::Up, kKeyTab, KeyModifierSuper, 3));
    r.receive(t.key(Type::Up, kKeySuper_L, KeyModifierSuper, 1));
    QVERIFY(r.held(kKeyAlt_L));
    r.receive(t.key(Type::Down, kKeyAlt_R, KeyModifierSuper | KeyModifierAlt, 4));
    QVERIFY(r.held(kKeyAlt_R));
    QVERIFY(!r.held(kKeyAlt_L));
    r.receive(t.key(Type::Up, kKeySuper_R, KeyModifierAlt, 2));
    QVERIFY(r.held(kKeyAlt_R));
    r.receive(t.key(Type::Up, kKeyAlt_R, 0, 4));
    QVERIFY(r.down.empty());
  }
  void randomizedLifecycleHasBalancedOutput()
  {
    Translator t(Translator::Habit::Mac);
    Receiver r;
    std::mt19937 random(20261215);
    const std::array<KeyID, 9> ids = {kKeySuper_L, kKeySuper_R, kKeyControl_L, kKeyShift_R, 'c',
                                      'v',         'q',         'a',           kKeyTab};
    std::array<bool, 9> held{};
    const auto mask = [&held] {
      return (held[0] || held[1] ? KeyModifierSuper : 0) | (held[2] ? KeyModifierControl : 0) |
             (held[3] ? KeyModifierShift : 0);
    };
    for (int step = 0; step < 3000; ++step) {
      auto index = random() % ids.size();
      if (step % 37 == 0) {
        r.receive(t.reset());
        QVERIFY(r.down.empty());
        t.enter(mask());
      } else if (step % 11 == 0) {
        r.receive(t.pointer());
      } else if (held[index] && random() % 3 == 0) {
        r.receive(t.key(Type::Repeat, ids[index], mask(), static_cast<KeyButton>(index + 1), 2));
      } else {
        held[index] = !held[index];
        r.receive(t.key(held[index] ? Type::Down : Type::Up, ids[index], mask(), static_cast<KeyButton>(index + 1)));
      }
    }
    r.receive(t.reset());
    QVERIFY(r.down.empty());
  }
  void sourceButtonsCannotCollideWithModifiers()
  {
    Translator t(Translator::Habit::Mac);
    Receiver r;
    r.receive(t.key(Type::Down, kKeySuper_L, KeyModifierSuper, 0x1ff));
    for (KeyButton source = 1; source < 30; ++source)
      r.receive(t.key(Type::Down, 'c', KeyModifierSuper, source));
    QCOMPARE(r.down.size(), size_t(30));
    r.receive(t.reset());
    QVERIFY(r.down.empty());
  }
};

QTEST_GUILESS_MAIN(ShortcutTranslatorTests)
#include "ShortcutTranslatorTests.moc"
