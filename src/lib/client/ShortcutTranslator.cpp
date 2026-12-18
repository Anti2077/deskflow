/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "ShortcutTranslator.h"

#include <algorithm>
#include <utility>

namespace deskflow {
namespace {
constexpr std::array<KeyID, 11> modifiers = {kKeyShift_L, kKeyShift_R, kKeyControl_L, kKeyControl_R,
                                             kKeyAlt_L,   kKeyAlt_R,   kKeyMeta_L,    kKeyMeta_R,
                                             kKeySuper_L, kKeySuper_R, kKeyAltGr};
constexpr auto chordMask =
    KeyModifierShift | KeyModifierControl | KeyModifierAlt | KeyModifierMeta | KeyModifierSuper | KeyModifierAltGr;
KeyID lower(KeyID id)
{
  return id >= 'A' && id <= 'Z' ? id + ('a' - 'A') : id;
}
} // namespace

ShortcutTranslator::ShortcutTranslator(Habit habit, std::set<KeyID> disabled)
    : m_habit(habit),
      m_disabled(std::move(disabled))
{
}

int ShortcutTranslator::modifierIndex(KeyID id)
{
  auto it = std::find(modifiers.begin(), modifiers.end(), id);
  return it == modifiers.end() ? -1 : static_cast<int>(it - modifiers.begin());
}

KeyModifierMask ShortcutTranslator::modifierMask(size_t index)
{
  constexpr std::array<KeyModifierMask, modifierCount> masks = {
      KeyModifierShift, KeyModifierShift, KeyModifierControl, KeyModifierControl, KeyModifierAlt,  KeyModifierAlt,
      KeyModifierMeta,  KeyModifierMeta,  KeyModifierSuper,   KeyModifierSuper,   KeyModifierAltGr
  };
  return masks[index];
}

bool ShortcutTranslator::superHeld() const
{
  return std::any_of(m_modifiers.begin(), m_modifiers.end(), [](const auto &item) {
    return item.second == kKeySuper_L || item.second == kKeySuper_R;
  });
}

bool ShortcutTranslator::matches(KeyID id, KeyModifierMask mask) const
{
  id = lower(id);
  if (id == kKeyTab)
    return m_habit == Habit::Mac && (mask & (chordMask & ~KeyModifierShift)) == KeyModifierSuper &&
           !m_disabled.contains(kKeyTab) && superHeld();
  constexpr std::array<KeyID, 10> keys = {'a', 'c', 'x', 'v', 'z', 's', 'f', 'p', 't', 'w'};
  return m_habit == Habit::Mac && (mask & chordMask) == KeyModifierSuper &&
         std::find(keys.begin(), keys.end(), id) != keys.end() && !m_disabled.contains(id) && superHeld();
}

KeyModifierMask ShortcutTranslator::outputMask() const
{
  auto mask = m_locks;
  for (size_t i = 0; i < modifierCount; ++i)
    if (m_outputModifiers[i])
      mask |= modifierMask(i);
  return mask;
}

void ShortcutTranslator::reconcile(Events &events)
{
  std::array<bool, modifierCount> wanted{};
  for (const auto &[source, id] : m_modifiers) {
    const auto index = modifierIndex(id);
    if (index >= 0)
      wanted[static_cast<size_t>(index)] = true;
  }
  if (m_habit == Habit::Mac) {
    const bool command = wanted[8] || wanted[9];
    if (m_superRole != SuperRole::Super)
      wanted[8] = wanted[9] = false;
    if (command && m_superRole == SuperRole::Control && !wanted[2] && !wanted[3])
      wanted[2] = true;
    if (command && m_superRole == SuperRole::Alt && !wanted[4] && !wanted[5])
      wanted[4] = true;
  }
  // Release obsolete modifiers before introducing replacements (Win must never leak into Ctrl+C).
  for (size_t i = 0; i < modifierCount; ++i) {
    if (m_outputModifiers[i] && !wanted[i]) {
      m_outputModifiers[i] = false;
      events.push_back({Type::Up, modifiers[i], outputMask(), static_cast<KeyButton>(i + 1)});
    }
  }
  for (size_t i = 0; i < modifierCount; ++i) {
    if (!m_outputModifiers[i] && wanted[i]) {
      m_outputModifiers[i] = true;
      events.push_back({Type::Down, modifiers[i], outputMask(), static_cast<KeyButton>(i + 1)});
    }
  }
}

KeyButton ShortcutTranslator::allocateButton() const
{
  // KeyState masks buttons to 9 bits. Reserve 1..11 for output modifiers and never collide with them.
  for (KeyButton button = modifierCount + 1; button < 0x200; ++button) {
    if (std::none_of(m_pressed.begin(), m_pressed.end(), [button](const auto &entry) {
          return entry.second.output == button;
        }))
      return button;
  }
  return 0;
}

ShortcutTranslator::Events ShortcutTranslator::key(
    Type type, KeyID id, KeyModifierMask mask, KeyButton source, int32_t count, const std::string &language,
    bool allowTranslation
)
{
  Events events;
  m_locks = mask & (KeyModifierCapsLock | KeyModifierNumLock | KeyModifierScrollLock);
  if (m_blocked != 0)
    m_blocked = mask & chordMask;
  if (source == 0 || m_blocked != 0)
    return events;

  const auto modifier = modifierIndex(id);
  if (modifier >= 0) {
    if (type == Type::Repeat)
      return events;
    const bool command = id == kKeySuper_L || id == kKeySuper_R;
    if (type == Type::Down) {
      const bool firstCommand = command && !superHeld();
      m_modifiers.emplace(source, id);
      if (firstCommand)
        m_superRole = m_habit == Habit::Mac ? SuperRole::Deferred : SuperRole::Super;
    } else {
      auto it = m_modifiers.find(source);
      if (it == m_modifiers.end())
        return events; // late up after reset/entry
      if (command && m_superRole == SuperRole::Deferred) {
        // A standalone Command tap remains a Win tap; translated chords never send a Win press.
        m_superRole = SuperRole::Super;
        reconcile(events);
      }
      m_modifiers.erase(it);
    }
    reconcile(events);
    return events;
  }

  auto it = m_pressed.find(source);
  if (type == Type::Up) {
    if (it != m_pressed.end()) {
      events.push_back({Type::Up, it->second.key, outputMask(), it->second.output, 1, it->second.language});
      m_pressed.erase(it);
    }
    return events;
  }
  if (type == Type::Repeat && it == m_pressed.end())
    return events;
  if (it == m_pressed.end()) {
    const auto button = allocateButton();
    if (button == 0)
      return events;
    // Once the switcher opens, foreground focus may change to an excluded app or the shell.
    // Keep subsequent Tab presses in the same Alt session until Command is released.
    const bool continuingSwitch = id == kKeyTab && m_superRole == SuperRole::Alt;
    it = m_pressed
             .emplace(source, Press{id, button, (allowTranslation || continuingSwitch) && matches(id, mask), language})
             .first;
  } else {
    type = Type::Repeat; // repeated key-down is not a second press
  }
  if (superHeld())
    m_superRole = !it->second.translated      ? SuperRole::Super
                  : it->second.key == kKeyTab ? SuperRole::Alt
                                              : SuperRole::Control;
  reconcile(events);
  events.push_back({type, it->second.key, outputMask(), it->second.output, count, it->second.language});
  return events;
}

ShortcutTranslator::Events ShortcutTranslator::pointer()
{
  Events events;
  if (superHeld() && m_superRole != SuperRole::Alt) {
    m_superRole = SuperRole::Super;
    reconcile(events);
  }
  return events;
}

ShortcutTranslator::Events ShortcutTranslator::reset()
{
  Events events;
  for (const auto &[source, press] : m_pressed)
    events.push_back({Type::Up, press.key, outputMask(), press.output, 1, press.language});
  m_pressed.clear();
  m_modifiers.clear();
  reconcile(events);
  m_superRole = SuperRole::Deferred;
  m_locks = 0;
  m_blocked = 0;
  return events;
}

void ShortcutTranslator::enter(KeyModifierMask mask)
{
  m_blocked = mask & chordMask;
  m_locks = mask & (KeyModifierCapsLock | KeyModifierNumLock | KeyModifierScrollLock);
}

} // namespace deskflow
