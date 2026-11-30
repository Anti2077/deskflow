/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "ServerProxy1_9.h"
#include "common/DisplayTopology.h"
#include "deskflow/ProtocolTypes.h"
#include "deskflow/ProtocolUtil.h"
#include <cstring>

void ServerProxy1_9::sendDisplays()
{
  const auto displays = deskflow::localDisplays();
  if (displays.isEmpty())
    return;
  const auto data = deskflow::encodeDisplays(displays).toStdString();
  ProtocolUtil::writef(getStream(), kMsgDDisplays, &data);
}
ServerProxy::ConnectionResult ServerProxy1_9::parseHandshakeMessage(const uint8_t *code)
{
  if (std::memcmp(code, kMsgQDisplays, 4) == 0) {
    sendDisplays();
    return ConnectionResult::Okay;
  }
  return ServerProxy1_8::parseHandshakeMessage(code);
}
ServerProxy::ConnectionResult ServerProxy1_9::parseMessage(const uint8_t *code)
{
  if (std::memcmp(code, kMsgQDisplays, 4) == 0) {
    sendDisplays();
    return ConnectionResult::Okay;
  }
  return ServerProxy1_8::parseMessage(code);
}
