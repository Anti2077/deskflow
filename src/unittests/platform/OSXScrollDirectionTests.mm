/*
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */
#include "platform/OSXScrollDelta.h"
#import <Cocoa/Cocoa.h>
#include <cmath>
#include <cstdio>
#include <initializer_list>

// Exercise real Quartz -> AppKit fields with the converter used by the event
// tap. Does not post events, move the pointer or alter system preferences.
int main()
{
  @autoreleasepool {
    int count = 0;
    for (const auto unit : {kCGScrollEventUnitLine, kCGScrollEventUnitPixel}) {
      for (const int nativeX : {-4, 0, 4}) {
        for (const int nativeY : {-2, 2}) {
          CGEventRef cg = CGEventCreateScrollWheelEvent(nullptr, unit, 2, nativeY, nativeX);
          if (!cg)
            return 1;
          NSEvent *event = [NSEvent eventWithCGEvent:cg];
          if (!event)
            return 1;
          const bool precise = event.hasPreciseScrollingDeltas;
          deskflow::OSXScrollDelta converter;
          const auto [x, y] = precise ? converter.precise(event.scrollingDeltaX, event.scrollingDeltaY, 3.0)
                                      : converter.wheel(
                                            CGEventGetIntegerValueField(cg, kCGScrollWheelEventDeltaAxis2),
                                            CGEventGetIntegerValueField(cg, kCGScrollWheelEventDeltaAxis1)
                                        );
          const auto sourceX =
              precise ? event.scrollingDeltaX : CGEventGetIntegerValueField(cg, kCGScrollWheelEventDeltaAxis2);
          const auto sourceY =
              precise ? event.scrollingDeltaY : CGEventGetIntegerValueField(cg, kCGScrollWheelEventDeltaAxis1);
          const bool valid = precise == (unit == kCGScrollEventUnitPixel) &&
                             x == std::lround(-sourceX * (precise ? 3.0 : 1.0)) &&
                             y == std::lround(sourceY * (precise ? 3.0 : 1.0)) &&
                             (nativeX == 0 ? x == 0 : x * nativeX < 0) && y * nativeY > 0;
          std::printf(
              "unit=%d native=(%d,%d) appkit=(%g,%g) protocol=(%d,%d) %s\n", int(unit), nativeX, nativeY,
              event.scrollingDeltaX, event.scrollingDeltaY, x, y, valid ? "PASS" : "FAIL"
          );
          CFRelease(cg);
          if (!valid)
            return 1;
          ++count;
        }
      }
    }
    std::printf("Native Quartz/AppKit capture conversion: %d cases passed\n", count);
  }
}
