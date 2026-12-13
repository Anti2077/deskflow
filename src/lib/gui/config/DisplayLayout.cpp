/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "DisplayLayout.h"
#include <algorithm>
#include <cmath>

namespace deskflow::gui {
namespace {
constexpr qreal epsilon = 0.01;
QString percent(qreal value)
{
  return QString::number(std::clamp(value, 0.0, 100.0), 'f', 6);
}
} // namespace

QStringList displayLinks(const LayoutComputer &source, const QList<LayoutComputer> &computers)
{
  QStringList result;
  for (const auto &target : computers) {
    if (source.name == target.name)
      continue;
    for (int direction = 0; direction < 4; ++direction) {
      const bool horizontal = direction < 2;
      const bool positive = direction == 0 || direction == 3;
      const auto &s = source.bounds;
      const auto &t = target.bounds;
      const qreal edge = horizontal ? (positive ? s.right() : s.left()) : (positive ? s.bottom() : s.top());
      const qreal targetEdge = horizontal ? (positive ? t.left() : t.right()) : (positive ? t.top() : t.bottom());
      if (std::abs(edge - targetEdge) > epsilon)
        continue;
      QList<QPair<qreal, qreal>> intervals;
      for (const auto &sd : source.displays) {
        const qreal se = horizontal ? (positive ? sd.right() : sd.left()) : (positive ? sd.bottom() : sd.top());
        if (std::abs(se - edge) > epsilon)
          continue;
        for (const auto &td : target.displays) {
          const qreal te = horizontal ? (positive ? td.left() : td.right()) : (positive ? td.top() : td.bottom());
          if (std::abs(te - targetEdge) > epsilon)
            continue;
          const auto start = std::max(horizontal ? sd.top() : sd.left(), horizontal ? td.top() : td.left());
          const auto end = std::min(horizontal ? sd.bottom() : sd.right(), horizontal ? td.bottom() : td.right());
          if (end - start > epsilon)
            intervals.append({start, end});
        }
      }
      std::sort(intervals.begin(), intervals.end());
      QList<QPair<qreal, qreal>> merged;
      for (const auto &interval : intervals) {
        if (!merged.isEmpty() && interval.first <= merged.last().second + epsilon)
          merged.last().second = std::max(merged.last().second, interval.second);
        else
          merged.append(interval);
      }
      for (const auto &[start, end] : merged) {
        const qreal sp = horizontal ? s.top() : s.left();
        const qreal tp = horizontal ? t.top() : t.left();
        const qreal size = horizontal ? s.height() : s.width();
        const qreal targetSize = horizontal ? t.height() : t.width();
        static const char *directions[] = {"right", "left", "up", "down"};
        result.append(QString("\t\t%1(%2,%3) = %4(%5,%6)")
                          .arg(
                              directions[direction], percent((start - sp) / size * 100),
                              percent((end - sp) / size * 100), target.name, percent((start - tp) / targetSize * 100),
                              percent((end - tp) / targetSize * 100)
                          ));
      }
    }
  }
  return result;
}

QPointF snapDesktop(const QRectF &candidate, const QList<QRectF> &others, qreal tolerance)
{
  QPointF result = candidate.topLeft();
  qreal bestX = tolerance, bestY = tolerance;
  for (const auto &other : others) {
    const qreal xs[] = {
        other.left() - candidate.width(), other.right(), other.left(), other.right() - candidate.width()
    };
    const qreal ys[] = {
        other.top() - candidate.height(), other.bottom(), other.top(), other.bottom() - candidate.height()
    };
    // Edge snap only when the perpendicular spans meet; alignment snap is useful nearby too.
    if (candidate.bottom() >= other.top() - tolerance && candidate.top() <= other.bottom() + tolerance) {
      for (auto x : xs) {
        if (std::abs(x - candidate.x()) < bestX) {
          bestX = std::abs(x - candidate.x());
          result.setX(x);
        }
      }
    }
    if (candidate.right() >= other.left() - tolerance && candidate.left() <= other.right() + tolerance) {
      for (auto y : ys) {
        if (std::abs(y - candidate.y()) < bestY) {
          bestY = std::abs(y - candidate.y());
          result.setY(y);
        }
      }
    }
  }
  return result;
}

bool layoutOverlaps(const QList<LayoutComputer> &computers)
{
  for (qsizetype i = 0; i < computers.size(); ++i)
    for (qsizetype j = i + 1; j < computers.size(); ++j) {
      const auto overlap = computers[i].bounds.intersected(computers[j].bounds);
      if (overlap.width() > epsilon && overlap.height() > epsilon)
        return true;
    }
  return false;
}
} // namespace deskflow::gui
