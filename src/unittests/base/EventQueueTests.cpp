/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "EventQueueTests.h"

#include "base/EventQueue.h"

#include <QTest>

#include <array>
#include <memory>
#include <vector>

void EventQueueTests::initTestCase()
{
  m_arch.init();
}

void EventQueueTests::dispatchEvent_noHandler_returnsFalse()
{
  EventQueue events;

  QVERIFY(!events.dispatchEvent(Event(EventTypes::ClientDisconnected, this)));
}

void EventQueueTests::dispatchEvent_noTypeHandler_dispatchesUnknownHandler()
{
  EventQueue events;
  bool fallbackCalled = false;
  events.addHandler(EventTypes::Unknown, this, [&fallbackCalled](const Event &) { fallbackCalled = true; });

  QVERIFY(events.dispatchEvent(Event(EventTypes::ClientDisconnected, this)));
  QVERIFY(fallbackCalled);
}

void EventQueueTests::dispatchEvent_handlerRemovesItself_keepsHandlerAliveUntilReturn()
{
  EventQueue events;
  auto handlerLifetime = std::make_shared<int>(1);
  std::weak_ptr<int> handlerLifetimeObserver = handlerLifetime;
  bool handlerAliveAfterRemoval = false;

  events.addHandler(
      EventTypes::ClientDisconnected, this,
      [this, &events, &handlerLifetimeObserver, &handlerAliveAfterRemoval, handlerLifetime](const Event &) {
        events.removeHandler(EventTypes::ClientDisconnected, this);
        handlerAliveAfterRemoval = handlerLifetime != nullptr && !handlerLifetimeObserver.expired();
      }
  );
  handlerLifetime.reset();

  QVERIFY(events.dispatchEvent(Event(EventTypes::ClientDisconnected, this)));
  QVERIFY(handlerAliveAfterRemoval);
  QVERIFY(handlerLifetimeObserver.expired());
}

void EventQueueTests::waitForReady_loopSignalledBeforeWait_returns()
{
  EventQueue events;
  events.addEvent(Event(EventTypes::Quit));
  events.loop();

  events.waitForReady();
}

void EventQueueTests::getEvent_continuouslyQueuedEvents_dispatchesExpiredTimer()
{
  EventQueue events;
  EventQueueTimer *timer = nullptr;
  bool timerDispatched = false;
  int queuedEventsDispatched = 0;
  constexpr int eventLimit = 32;

  events.addHandler(EventTypes::Timer, this, [&](const Event &) {
    timerDispatched = true;
    events.addEvent(Event(EventTypes::Quit));
  });
  events.addHandler(EventTypes::ClientDisconnected, this, [&](const Event &) {
    ++queuedEventsDispatched;
    if (timerDispatched)
      return;

    // Keep the queue nonempty after the timer becomes due. Bound the loop so a regression cannot hang the suite.
    if (!timer) {
      timer = events.newOneShotTimer(0.001, this);
      QTest::qSleep(5);
    }
    if (queuedEventsDispatched < eventLimit)
      events.addEvent(Event(EventTypes::ClientDisconnected, this));
    else
      events.addEvent(Event(EventTypes::Quit));
  });
  events.addEvent(Event(EventTypes::ClientDisconnected, this));

  events.loop();
  events.deleteTimer(timer);

  QVERIFY2(timerDispatched, "Queued input must not starve an expired timer indefinitely");
  QVERIFY(queuedEventsDispatched < eventLimit);
}

void EventQueueTests::getEvent_bufferedHandlerReplacesExpiredTimer_doesNotDispatchOldTimer()
{
  EventQueue events;
  events.addEvent(Event(EventTypes::Quit));
  events.loop();

  auto *timer = events.newOneShotTimer(0.001, this);
  bool timerDispatched = false;
  bool handlerDispatched = false;
  events.addHandler(EventTypes::Timer, this, [&](const Event &) { timerDispatched = true; });
  events.addHandler(EventTypes::ClientConnected, this, [&](const Event &) {
    handlerDispatched = true;
    events.deleteTimer(timer);
    timer = events.newOneShotTimer(60.0, this);
  });
  events.addEvent(Event(EventTypes::ClientConnected, this));
  events.addEvent(Event(EventTypes::ClientDisconnected, this));
  QTest::qSleep(5);

  Event first;
  const bool gotFirst = events.getEvent(first, 0.0);
  if (gotFirst)
    events.dispatchEvent(first);
  Event second;
  const bool gotSecond = events.getEvent(second, 0.0);
  if (gotSecond)
    events.dispatchEvent(second);
  events.deleteTimer(timer);

  QVERIFY(gotFirst);
  QCOMPARE(first.getType(), EventTypes::ClientConnected);
  QVERIFY(handlerDispatched);
  QVERIFY(gotSecond);
  QCOMPARE(second.getType(), EventTypes::ClientDisconnected);
  QVERIFY(!timerDispatched);
}

void EventQueueTests::getEvent_multipleExpiredTimersAndBufferedEvents_bothProgressInFifoOrder()
{
  EventQueue events;
  events.addEvent(Event(EventTypes::Quit));
  events.loop();

  std::array<EventQueueTimer *, 3> timers;
  std::array<int, 3> targets = {0, 1, 2};
  std::vector<int> bufferedOrder;
  int timersDispatched = 0;
  events.addHandler(EventTypes::Timer, this, [&](const Event &) { ++timersDispatched; });
  for (int i = 0; i < 3; ++i) {
    timers[i] = events.newOneShotTimer(0.001, this);
    events.addHandler(EventTypes::ClientDisconnected, &targets[i], [&, i](const Event &) {
      bufferedOrder.push_back(i);
    });
    events.addEvent(Event(EventTypes::ClientDisconnected, &targets[i]));
  }
  QTest::qSleep(5);

  bool bothProgressed = false;
  int eventsDispatched = 0;
  for (; eventsDispatched < 6; ++eventsDispatched) {
    Event event;
    if (!events.getEvent(event, 0.0))
      break;
    events.dispatchEvent(event);
    if (eventsDispatched == 1)
      bothProgressed = timersDispatched > 0 && !bufferedOrder.empty();
  }
  for (auto *timer : timers)
    events.deleteTimer(timer);

  QVERIFY2(bothProgressed, "An overdue timer and buffered input must both make bounded progress");
  QCOMPARE(eventsDispatched, 6);
  QCOMPARE(timersDispatched, 3);
  QVERIFY(bufferedOrder == std::vector<int>({0, 1, 2}));
}

QTEST_MAIN(EventQueueTests)
