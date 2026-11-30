/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "CoreIpc.h"

#include "CoreIpcServer.h"

#include <QMetaEnum>

void ipcSendToClient(const QString &command, const QString &args)
{
  // Queued because callers may not be on the main thread,
  // and QLocalSocket can only be written to from its owning thread.
  auto *server = deskflow::core::ipc::CoreIpcServer::instanceOrNull();
  if (!server)
    return;
  QMetaObject::invokeMethod(
      server,
      [command, args] {
        auto &server = deskflow::core::ipc::CoreIpcServer::instance();
        if (command == "displayTopology")
          server.publishDisplayTopology(args);
        else if (command == "resetDisplayTopology")
          server.resetDisplayTopology(args);
        else
          server.broadcastCommand(command, args);
      },
      Qt::QueuedConnection
  );
}

void ipcSendConnectionState(deskflow::core::ConnectionState state)
{
  const auto metaEnum = QMetaEnum::fromType<deskflow::core::ConnectionState>();
  ipcSendToClient(QStringLiteral("connectionState"), metaEnum.valueToKey(static_cast<int>(state)));
}
