/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "deskflow/KeyTypes.h"

#include <array>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace deskflow {

// A connection-local translator for Mac keyboards controlling a Windows receiver.
// Output buttons are allocated locally: source scan codes are identities, not Windows scan codes.
class ShortcutTranslator
{
public:
  enum class Habit
  {
    Windows,
    Mac
  };
  enum class Type
  {
    Down,
    Repeat,
    Up
  };
  struct Event
  {
    Type type;
    KeyID key;
    KeyModifierMask mask;
    KeyButton button;
    int32_t count = 1;
    std::string language = {};
  };
  using Events = std::vector<Event>;

  explicit ShortcutTranslator(Habit habit = Habit::Windows, std::set<KeyID> disabled = {});
  Events
  key(Type type, KeyID id, KeyModifierMask mask, KeyButton source, int32_t count = 1, const std::string &language = {},
      bool allowTranslation = true);
  Events pointer();
  Events reset();
  // Modifiers held before entry must be released before starting a new chord.
  void enter(KeyModifierMask mask);

private:
  enum class SuperRole
  {
    Deferred,
    Control,
    Alt,
    Super
  };
  struct Press
  {
    KeyID key;
    KeyButton output;
    bool translated;
    std::string language;
  };
  static constexpr size_t modifierCount = 11;
  static int modifierIndex(KeyID id);
  static KeyModifierMask modifierMask(size_t index);
  void reconcile(Events &events);
  KeyModifierMask outputMask() const;
  KeyButton allocateButton() const;
  bool matches(KeyID id, KeyModifierMask mask) const;
  bool superHeld() const;

  Habit m_habit;
  std::set<KeyID> m_disabled;
  std::map<KeyButton, KeyID> m_modifiers;
  std::map<KeyButton, Press> m_pressed;
  std::array<bool, modifierCount> m_outputModifiers{};
  SuperRole m_superRole = SuperRole::Deferred;
  KeyModifierMask m_locks = 0;
  KeyModifierMask m_blocked = 0;
};

} // namespace deskflow
