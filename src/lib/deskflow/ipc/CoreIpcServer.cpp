/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2025-2026 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "CoreIpcServer.h"

#include "base/Log.h"
#include "common/Constants.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>

namespace deskflow::core::ipc {

static CoreIpcServer *s_instance = nullptr;

CoreIpcServer::CoreIpcServer(QObject *parent) : IpcServer(parent, kCoreIpcName, QStringLiteral("core"))
{
  assert(s_instance == nullptr);
  s_instance = this;
}

CoreIpcServer *CoreIpcServer::instanceOrNull()
{
  return s_instance;
}

CoreIpcServer &CoreIpcServer::instance()
{
  assert(s_instance != nullptr);
  return *s_instance;
}

void CoreIpcServer::resetDisplayTopology(const QString &name)
{
  m_displayReports.remove(QString::fromUtf8(QByteArray::fromBase64(name.toLatin1(), QByteArray::Base64UrlEncoding)));
  broadcastCurrentState("resetDisplayTopology", name);
}

void CoreIpcServer::publishDisplayTopology(const QString &args)
{
  const auto report =
      QJsonDocument::fromJson(QByteArray::fromBase64(args.toLatin1(), QByteArray::Base64UrlEncoding)).object();
  const auto name = report["computer"].toString();
  if (name.isEmpty() || args.size() > 100000 || (m_displayReports.size() >= 100 && !m_displayReports.contains(name)))
    return;
  const auto previous =
      QJsonDocument::fromJson(
          QByteArray::fromBase64(m_displayReports.value(name).toLatin1(), QByteArray::Base64UrlEncoding)
      )
          .object();
  if (report["fallback"].toBool() && !previous.isEmpty() && !previous["fallback"].toBool())
    return;
  if (m_displayReports.value(name) == args)
    return;
  m_displayReports[name] = args;
  broadcastCurrentState("displayTopology", args);
}

void CoreIpcServer::processCommand(QLocalSocket *clientSocket, const QString &command, const QStringList &parts)
{
  Q_UNUSED(parts)
  if (command == "getDisplayTopologies") {
    for (const auto &report : std::as_const(m_displayReports))
      writeToClientSocket(clientSocket, QStringLiteral("displayTopology=%1").arg(report));
    return;
  }
  if (command == QStringLiteral("stop")) {
    LOG_DEBUG("core ipc server got stop message");
    writeToClientSocket(clientSocket, QStringLiteral("ok"));
    broadcastCommand(QStringLiteral("bye"));
    Q_EMIT stopProcessRequested();
    return;
  }
  LOG_WARN("core ipc server got unknown command: %s", command.toUtf8().constData());
}

} // namespace deskflow::core::ipc
