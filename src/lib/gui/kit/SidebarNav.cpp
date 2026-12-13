/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "SidebarNav.h"

#include "Tokens.h"

#include <QButtonGroup>
#include <QIcon>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

namespace deskflow::gui::kit {

SidebarNav::SidebarNav(QWidget *parent)
    : QWidget(parent),
      m_layout(new QVBoxLayout(this)),
      m_group(new QButtonGroup(this))
{
  setObjectName(QStringLiteral("kitSidebarNav"));
  m_layout->setContentsMargins(tokens::SpaceSm, tokens::SpaceSm, tokens::SpaceSm, tokens::SpaceSm);
  m_layout->setSpacing(tokens::SpaceXs);
  m_group->setExclusive(true);

  connect(m_group, &QButtonGroup::idClicked, this, [this](int id) {
    const auto it = m_ids.constFind(id);
    if (it != m_ids.constEnd())
      Q_EMIT currentChanged(it.value());
  });
}

void SidebarNav::addItem(const QString &id, const QString &title, const QString &iconName)
{
  auto *button = new QPushButton(title, this);
  button->setObjectName(QStringLiteral("kitNavItem"));
  button->setCheckable(true);
  button->setCursor(Qt::PointingHandCursor);
  button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  button->setMinimumHeight(tokens::NavItemHeight);
  button->setToolTip(title);

  if (!iconName.isEmpty()) {
    const auto icon = QIcon::fromTheme(iconName);
    if (!icon.isNull())
      button->setIcon(icon);
  }

  const int buttonId = m_nextId++;
  m_group->addButton(button, buttonId);
  m_ids.insert(buttonId, id);
  m_buttons.insert(id, button);
  m_layout->addWidget(button);
}

void SidebarNav::addSection(const QString &title)
{
  auto *label = new QLabel(title, this);
  label->setObjectName(QStringLiteral("kitNavSection"));
  m_layout->addWidget(label);
}

void SidebarNav::addStretch()
{
  m_layout->addStretch(1);
}

void SidebarNav::setCurrentId(const QString &id)
{
  const auto it = m_buttons.constFind(id);
  if (it == m_buttons.constEnd())
    return;

  const QSignalBlocker blocker(m_group);
  it.value()->setChecked(true);
}

void SidebarNav::setItemEnabled(const QString &id, bool enabled)
{
  const auto it = m_buttons.constFind(id);
  if (it != m_buttons.constEnd())
    it.value()->setEnabled(enabled);
}

QString SidebarNav::currentId() const
{
  for (auto it = m_buttons.constBegin(); it != m_buttons.constEnd(); ++it) {
    if (it.value()->isChecked())
      return it.key();
  }
  return {};
}

} // namespace deskflow::gui::kit
