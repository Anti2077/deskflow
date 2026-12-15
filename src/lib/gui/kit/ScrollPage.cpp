/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "kit/ScrollPage.h"

#include <QFrame>
#include <QLayout>
#include <QScrollArea>
#include <QStackedWidget>

namespace deskflow::gui::kit {

void wrapPageInScrollArea(QStackedWidget *stack, QWidget *page)
{
  if (!stack || !page)
    return;

  const int index = stack->indexOf(page);
  if (index < 0)
    return;

  auto *area = new QScrollArea;
  area->setObjectName(QStringLiteral("kitScrollArea"));
  area->setFrameShape(QFrame::NoFrame);
  area->setWidgetResizable(true);
  area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  // Keep labels and rows at their layout minimum instead of clipping them
  // when the available height is smaller than the settings page.
  if (page->layout())
    page->layout()->setSizeConstraint(QLayout::SetMinimumSize);
  area->setWidget(page);
  stack->insertWidget(index, area);
  stack->removeWidget(page);
}

QWidget *hostOf(QWidget *page)
{
  if (!page)
    return nullptr;

  for (auto *parent = page->parentWidget(); parent; parent = parent->parentWidget()) {
    if (qobject_cast<QScrollArea *>(parent))
      return parent;
  }
  return page;
}

QWidget *pageOf(QWidget *stackWidget)
{
  if (auto *area = qobject_cast<QScrollArea *>(stackWidget))
    return area->widget();
  return stackWidget;
}

} // namespace deskflow::gui::kit
