/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace deskflow {

inline double inputScale(double value, double minimum = 0.01, double maximum = 10.0)
{
  return std::isfinite(value) ? std::clamp(value, minimum, maximum) : 1.0;
}

// Keep sub-unit motion instead of discarding it on every input event.
// Instances belong to one input stream; reset them when focus changes.
class InputDelta
{
public:
  int32_t apply(double delta, double scale = 1.0,
                int32_t limit = (std::numeric_limits<int32_t>::max)())
  {
    if (!std::isfinite(delta) || !std::isfinite(scale) || limit <= 0) {
      reset();
      return 0;
    }
    double value = delta * scale + m_remainder;
    if (!std::isfinite(value)) {
      reset();
      return 0;
    }
    // Avoid losing a whole unit to floating-point error (for example ten 0.1 steps).
    const double nearest = std::round(value);
    if (std::abs(value - nearest) < 1e-9)
      value = nearest;
    // Saturate before conversion. Do not replay clipped motion later.
    if (value >= limit) {
      reset();
      return limit;
    }
    if (value <= -static_cast<double>(limit)) {
      reset();
      return -limit;
    }
    const auto result = static_cast<int32_t>(value);
    m_remainder = value - result;
    return result;
  }

  void reset()
  {
    m_remainder = 0.0;
  }

private:
  double m_remainder = 0.0;
};

} // namespace deskflow
