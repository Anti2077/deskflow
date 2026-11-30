/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once
#include <QList>
#include <QRectF>
#include <QStringList>

namespace deskflow::gui {
struct LayoutComputer
{
  QString name;
  QRectF bounds;
  QList<QRectF> displays;
};
// Generate only links along touching outer desktop edges. Existing core protocol
// expresses an edge as a percentage of the entire desktop, not a display ID.
QStringList displayLinks(const LayoutComputer &source, const QList<LayoutComputer> &computers);
QPointF snapDesktop(const QRectF &candidate, const QList<QRectF> &others, qreal tolerance);
bool layoutOverlaps(const QList<LayoutComputer> &computers);
} // namespace deskflow::gui
