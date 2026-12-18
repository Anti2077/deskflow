/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */
#pragma once

#include <QWidget>
#include <array>

class QCheckBox;
class QRadioButton;
class QLabel;
class QEvent;
class QLineEdit;

class ShortcutSettingsWidget : public QWidget
{
  Q_OBJECT
public:
  explicit ShortcutSettingsWidget(QWidget *parent = nullptr);
  void load(bool defaults = false);
  void save() const;
  bool isModified(bool defaults = false) const;
  void updateControls();

Q_SIGNALS:
  void edited();

protected:
  void changeEvent(QEvent *event) override;

private:
  void retranslate();
  QCheckBox *m_enabled;
  QRadioButton *m_windows;
  QRadioButton *m_mac;
  QLabel *m_title;
  QLabel *m_description;
  QLabel *m_preview;
  QLabel *m_scope;
  QLabel *m_exclusionLabel;
  QLineEdit *m_excludedApps;
  std::array<QCheckBox *, 11> m_rules{};
};
