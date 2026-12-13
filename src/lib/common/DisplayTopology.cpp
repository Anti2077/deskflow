/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "DisplayTopology.h"

#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMutex>
#include <QMutexLocker>
#include <QScreen>
#include <QThread>
#include <cmath>

namespace deskflow {
namespace {
QMutex snapshotMutex;
DisplayList snapshot;
bool monitoring = false;

void updateSnapshot()
{
  DisplayList displays;
  for (const auto *screen : QGuiApplication::screens()) {
    if (screen->geometry().isValid())
      displays.append({screen->name(), screen->geometry(), screen == QGuiApplication::primaryScreen()});
  }
  QMutexLocker lock(&snapshotMutex);
  snapshot = displays;
}

void watchScreen(QScreen *screen)
{
  QObject::connect(screen, &QScreen::geometryChanged, qGuiApp, updateSnapshot);
  QObject::connect(screen, &QScreen::primaryOrientationChanged, qGuiApp, updateSnapshot);
}
} // namespace

void startLocalDisplayMonitor()
{
  Q_ASSERT(qGuiApp && QThread::currentThread() == qGuiApp->thread());
  if (monitoring)
    return;
  monitoring = true;
  for (auto *screen : QGuiApplication::screens())
    watchScreen(screen);
  QObject::connect(qGuiApp, &QGuiApplication::screenAdded, qGuiApp, [](QScreen *screen) {
    watchScreen(screen);
    updateSnapshot();
  });
  QObject::connect(qGuiApp, &QGuiApplication::screenRemoved, qGuiApp, updateSnapshot);
  QObject::connect(qGuiApp, &QGuiApplication::primaryScreenChanged, qGuiApp, updateSnapshot);
  updateSnapshot();
}

DisplayList localDisplays()
{
  QMutexLocker lock(&snapshotMutex);
  return snapshot;
}

QByteArray encodeDisplays(const DisplayList &displays)
{
  QJsonArray array;
  for (const auto &display : displays) {
    const auto &g = display.geometry;
    array.append(
        QJsonObject{
            {"name", display.name},
            {"x", g.x()},
            {"y", g.y()},
            {"w", g.width()},
            {"h", g.height()},
            {"primary", display.primary}
        }
    );
  }
  return QJsonDocument(array).toJson(QJsonDocument::Compact);
}

bool decodeDisplays(const QByteArray &bytes, DisplayList &displays)
{
  if (bytes.size() > 65536)
    return false;
  const auto doc = QJsonDocument::fromJson(bytes);
  if (!doc.isArray() || doc.array().isEmpty() || doc.array().size() > 64)
    return false;
  DisplayList result;
  for (const auto &value : doc.array()) {
    if (!value.isObject())
      return false;
    const auto o = value.toObject();
    for (const auto *key : {"x", "y", "w", "h"}) {
      if (!o[key].isDouble() || !std::isfinite(o[key].toDouble()) || std::abs(o[key].toDouble()) > 1000000)
        return false;
    }
    const QRectF geometry(o["x"].toDouble(), o["y"].toDouble(), o["w"].toDouble(), o["h"].toDouble());
    if (geometry.width() < 1 || geometry.height() < 1 || !o["name"].isString() || o["name"].toString().size() > 256)
      return false;
    result.append({o["name"].toString(), geometry, o["primary"].toBool()});
  }
  displays = result;
  return true;
}

QRectF displayBounds(const DisplayList &displays)
{
  QRectF result;
  for (const auto &display : displays)
    result = result.united(display.geometry);
  return result;
}
} // namespace deskflow
