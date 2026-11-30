/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "ClientProxy1_9.h"
#include "base/IEventQueue.h"
#include "common/DisplayTopology.h"
#include "deskflow/DeskflowException.h"
#include "deskflow/ProtocolUtil.h"
#include "deskflow/ipc/CoreIpc.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <cstring>

ClientProxy1_9::ClientProxy1_9(const std::string &name, deskflow::IStream *stream, Server *server, IEventQueue *events)
    : ClientProxy1_8(name, stream, server, events),
      m_displayEvents(events),
      m_displayTimer(events->newTimer(3.0, nullptr))
{
  requestDisplays();
  if (m_displayTimer)
    events->addHandler(EventTypes::Timer, m_displayTimer, [this](const auto &) { requestDisplays(); });
}

ClientProxy1_9::~ClientProxy1_9()
{
  if (m_displayTimer) {
    m_displayEvents->removeHandler(EventTypes::Timer, m_displayTimer);
    m_displayEvents->deleteTimer(m_displayTimer);
  }
}

bool ClientProxy1_9::parseMessage(const uint8_t *code)
{
  if (std::memcmp(code, kMsgDDisplays, 4) != 0)
    return ClientProxy1_8::parseMessage(code);
  std::string data;
  if (!ProtocolUtil::readf(getStream(), kMsgDDisplays + 4, &data))
    throw BadClientException();
  deskflow::DisplayList displays;
  if (!deskflow::decodeDisplays(QByteArray::fromStdString(data), displays))
    throw BadClientException();
  {
    const QJsonObject report{
        {"computer", QString::fromStdString(getName())},
        {"displays", QJsonDocument::fromJson(QByteArray::fromStdString(data)).array()}
    };
    const auto bytes = QJsonDocument(report).toJson(QJsonDocument::Compact);
    // URL-safe base64 without padding also avoids the IPC '=' and newline delimiters.
    ipcSendToClient(
        "displayTopology",
        QString::fromLatin1(bytes.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals))
    );
  }
  return true;
}

void ClientProxy1_9::requestDisplays()
{
  ProtocolUtil::writef(getStream(), kMsgQDisplays);
}
