/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QByteArray>
#include <QList>
#include <QRectF>
#include <QString>

namespace deskflow {

struct DisplayInfo
{
  QString name;
  QRectF geometry;
  bool primary = false;
  bool operator==(const DisplayInfo &) const = default;
};
using DisplayList = QList<DisplayInfo>;

// Only startLocalDisplayMonitor touches QScreen, on the application thread.
// Network workers read an immutable snapshot under a mutex.
void startLocalDisplayMonitor();
DisplayList localDisplays();
QByteArray encodeDisplays(const DisplayList &displays);
bool decodeDisplays(const QByteArray &bytes, DisplayList &displays);
QRectF displayBounds(const DisplayList &displays);

} // namespace deskflow
