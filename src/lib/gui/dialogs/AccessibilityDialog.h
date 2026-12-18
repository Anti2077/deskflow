/*
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */
#pragma once

#include <QDialog>
#include <functional>

class QLabel;
class QTimer;

namespace deskflow::gui {

// Native calls are injected so the permission lifecycle can be tested without
// changing the machine's real privacy settings.
struct AccessibilityActions
{
  std::function<bool()> isTrusted;
  std::function<void()> requestPermission;
  std::function<void()> openSettings;
  std::function<QString()> resetPermission;
};

class AccessibilityDialog : public QDialog
{
  Q_OBJECT
public:
  explicit AccessibilityDialog(AccessibilityActions actions, bool resetOnOpen, QWidget *parent = nullptr);

  static QString resetFailedMessage();
  static QString recordFailedMessage();

private:
  void checkPermission();
  void requestPermission();
  void resetPermission();
  AccessibilityActions m_actions;
  QLabel *m_status;
  QTimer *m_timer;
};

bool waitForAccessibility(AccessibilityActions actions, bool resetOnOpen);

} // namespace deskflow::gui
