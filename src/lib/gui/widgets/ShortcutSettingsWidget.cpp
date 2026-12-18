/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */
#include "ShortcutSettingsWidget.h"

#include "common/Settings.h"

#include <QCheckBox>
#include <QEvent>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QRadioButton>
#include <QRegularExpression>
#include <QVBoxLayout>

namespace {
const std::array<QString, 11> keys = {"c", "x", "v", "a", "z", "s", "f", "p", "t", "w", "tab"};
}

ShortcutSettingsWidget::ShortcutSettingsWidget(QWidget *parent)
    : QWidget(parent),
      m_enabled(new QCheckBox(this)),
      m_windows(new QRadioButton(this)),
      m_mac(new QRadioButton(this)),
      m_title(new QLabel(this)),
      m_description(new QLabel(this)),
      m_preview(new QLabel(this)),
      m_scope(new QLabel(this)),
      m_exclusionLabel(new QLabel(this)),
      m_excludedApps(new QLineEdit(this))
{
  setObjectName(QStringLiteral("shortcutSettings"));
  m_title->setObjectName(QStringLiteral("kitCardTitle"));
  m_enabled->setObjectName(QStringLiteral("shortcutEnabled"));
  m_windows->setObjectName(QStringLiteral("shortcutWindowsHabit"));
  m_mac->setObjectName(QStringLiteral("shortcutMacHabit"));
  m_preview->setObjectName(QStringLiteral("shortcutPreview"));
  auto layout = new QVBoxLayout(this);
  layout->setContentsMargins(20, 12, 20, 12);
  layout->setSpacing(10);
  layout->addWidget(m_title);
  for (auto label : {m_description, m_preview, m_scope})
    label->setWordWrap(true);
  layout->addWidget(m_description);
  layout->addWidget(m_enabled);
  layout->addWidget(m_windows);
  layout->addWidget(m_mac);
  layout->addWidget(m_preview);
  auto rules = new QGridLayout;
  for (size_t i = 0; i < keys.size(); ++i) {
    m_rules[i] = new QCheckBox(this);
    m_rules[i]->setObjectName(QStringLiteral("shortcutRule_%1").arg(keys[i]));
    rules->addWidget(m_rules[i], static_cast<int>(i / 2), static_cast<int>(i % 2));
    connect(m_rules[i], &QCheckBox::toggled, this, &ShortcutSettingsWidget::edited);
  }
  layout->addLayout(rules);
  layout->addWidget(m_exclusionLabel);
  layout->addWidget(m_excludedApps);
  m_excludedApps->setObjectName(QStringLiteral("shortcutExcludedApps"));
  m_exclusionLabel->setWordWrap(true);
  m_exclusionLabel->setBuddy(m_excludedApps);
  connect(m_excludedApps, &QLineEdit::textChanged, this, &ShortcutSettingsWidget::edited);
  layout->addWidget(m_scope);
  for (auto button :
       {static_cast<QAbstractButton *>(m_enabled), static_cast<QAbstractButton *>(m_windows),
        static_cast<QAbstractButton *>(m_mac)}) {
    connect(button, &QAbstractButton::toggled, this, [this] {
      updateControls();
      Q_EMIT edited();
    });
  }
  connect(Settings::instance(), &Settings::settingsWritableChanged, this, &ShortcutSettingsWidget::updateControls);
  retranslate();
  load();
}

void ShortcutSettingsWidget::retranslate()
{
  m_title->setText(tr("Shortcut habits (experimental)"));
  m_description->setText(tr(
      "Experimental and off by default. Enable familiar shortcuts when controlling this Windows computer from a Mac."
  ));
  m_enabled->setText(tr("Translate shortcuts"));
  m_windows->setText(tr("I am used to Windows shortcuts"));
  m_mac->setText(tr("I am used to Mac shortcuts"));
  const std::array<QString, 11> labels = {tr("Copy"),    tr("Cut"),   tr("Paste"),      tr("Select all"),
                                          tr("Undo"),    tr("Save"),  tr("Find"),       tr("Print"),
                                          tr("New tab"), tr("Close"), tr("Switch apps")};
  for (size_t i = 0; i < keys.size(); ++i)
    m_rules[i]->setText(
        tr("%1 (%2)").arg(labels[i], (keys[i] == QStringLiteral("tab") ? QStringLiteral("Tab") : keys[i].toUpper()))
    );
  m_exclusionLabel->setText(tr("Keep original shortcuts in these apps (process names separated by semicolons):"));
  m_scope->setText(
      tr("Applies to remote input only. Unchecked rules and other combinations are sent unchanged. "
         "Terminal windows and Remote Desktop are excluded by default. Command+Tab switches apps with Alt+Tab; Shift "
         "reverses direction. Redo and quit have no "
         "translation rules in this version. "
         "Saving restarts the connection; release held keys before using the new setting.")
  );
  updateControls();
}

void ShortcutSettingsWidget::changeEvent(QEvent *event)
{
  QWidget::changeEvent(event);
  if (event->type() == QEvent::LanguageChange)
    retranslate();
}

void ShortcutSettingsWidget::updateControls()
{
  const bool writable = Settings::isWritable();
#if defined(Q_OS_WIN)
  const bool supported = true;
#else
  const bool supported = false;
#endif
  m_enabled->setEnabled(writable && supported);
  m_windows->setEnabled(writable && supported && m_enabled->isChecked());
  m_mac->setEnabled(writable && supported && m_enabled->isChecked());
  m_excludedApps->setEnabled(writable && supported && m_enabled->isChecked() && m_mac->isChecked());
  for (auto rule : m_rules)
    rule->setEnabled(writable && supported && m_enabled->isChecked() && m_mac->isChecked());
  m_preview->setText(
      !supported                ? tr("Available on the Windows receiving computer.")
      : !m_enabled->isChecked() ? tr("Translation is off: keep the original shortcuts.")
      : m_mac->isChecked()
          ? tr("Copy: Command+C → Ctrl+C. Switch apps: Command+Tab → Alt+Tab. Plain Ctrl+C keeps its original meaning.")
          : tr("Copy: Ctrl+C → Ctrl+C. Windows shortcuts stay unchanged.")
  );
}

void ShortcutSettingsWidget::load(bool defaults)
{
  const auto value = defaults ? &Settings::defaultValue : &Settings::value;
  m_enabled->setChecked(value(Settings::Client::ShortcutTranslation).toBool());
  const bool mac = value(Settings::Client::ShortcutHabit).toString() == QStringLiteral("mac");
  m_mac->setChecked(mac);
  m_windows->setChecked(!mac);
  m_excludedApps->setText(value(Settings::Client::ShortcutExcludedApps).toStringList().join(QStringLiteral("; ")));
  const auto disabled = value(Settings::Client::ShortcutDisabledKeys).toStringList();
  for (size_t i = 0; i < keys.size(); ++i)
    m_rules[i]->setChecked(!disabled.contains(keys[i]));
  updateControls();
}

void ShortcutSettingsWidget::save() const
{
  Settings::setValue(Settings::Client::ShortcutTranslation, m_enabled->isChecked());
  Settings::setValue(
      Settings::Client::ShortcutHabit, m_mac->isChecked() ? QStringLiteral("mac") : QStringLiteral("windows")
  );
  auto excluded = m_excludedApps->text().split(';', Qt::SkipEmptyParts);
  for (auto &name : excluded)
    name = name.trimmed();
  excluded.removeAll(QString());
  excluded.removeDuplicates();
  Settings::setValue(Settings::Client::ShortcutExcludedApps, excluded);
  QStringList disabled;
  for (size_t i = 0; i < keys.size(); ++i)
    if (!m_rules[i]->isChecked())
      disabled << keys[i];
  Settings::setValue(Settings::Client::ShortcutDisabledKeys, disabled);
}

bool ShortcutSettingsWidget::isModified(bool defaults) const
{
  const auto value = defaults ? &Settings::defaultValue : &Settings::value;
  if (m_enabled->isChecked() != value(Settings::Client::ShortcutTranslation).toBool() ||
      m_mac->isChecked() != (value(Settings::Client::ShortcutHabit).toString() == QStringLiteral("mac")))
    return true;
  if (m_excludedApps->text() != value(Settings::Client::ShortcutExcludedApps).toStringList().join(QStringLiteral("; ")))
    return true;
  const auto disabled = value(Settings::Client::ShortcutDisabledKeys).toStringList();
  for (size_t i = 0; i < keys.size(); ++i)
    if (m_rules[i]->isChecked() == disabled.contains(keys[i]))
      return true;
  return false;
}
