/*
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */
#pragma once

#include "common/InputDelta.h"
#include <utility>

namespace deskflow {

// AppKit/Quartz positive X scrolls left; DMWM and Windows HWHEEL use right.
// The system has already applied the user's natural-scrolling preference.
// Convert X once at capture; keep Y, calibration and fractional motion intact.
class OSXScrollDelta
{
public:
  std::pair<int32_t, int32_t> precise(double x, double y, double unitsPerPoint)
  {
    return {m_x.apply(-x, unitsPerPoint, INT16_MAX), m_y.apply(y, unitsPerPoint, INT16_MAX)};
  }

  static std::pair<int32_t, int32_t> wheel(int32_t x, int32_t y)
  {
    // A negation of INT32_MIN cannot be represented; saturate instead.
    return {x == (std::numeric_limits<int32_t>::min)() ? (std::numeric_limits<int32_t>::max)() : -x, y};
  }

  void reset()
  {
    m_x.reset();
    m_y.reset();
  }

private:
  InputDelta m_x;
  InputDelta m_y;
};

} // namespace deskflow
