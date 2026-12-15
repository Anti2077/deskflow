/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "kit/ScrollPage.h"

#include <QFrame>
#include <QLayout>
#include <QScrollArea>
#include <QScrollBar>
#include <QStackedWidget>

namespace deskflow::gui::kit {
namespace {

class PageScrollArea : public QScrollArea
{
public:
  QSize minimumSizeHint() const override
  {
    auto hint = QScrollArea::minimumSizeHint();
    if (const auto *page = widget()) {
      // The horizontal scrollbar is hidden, so the containing dialog must
      // reserve the page's minimum width, including room for vertical scrolling.
      const int width = qMax(page->minimumSizeHint().width(), page->minimumWidth());
      hint.setWidth(qMax(hint.width(), width + 2 * frameWidth() + verticalScrollBar()->sizeHint().width()));
    }
    return hint;
  }
};

} // namespace

void wrapPageInScrollArea(QStackedWidget *stack, QWidget *page)
{
  if (!stack || !page)
    return;

  const int index = stack->indexOf(page);
  if (index < 0)
    return;

  auto *area = new PageScrollArea;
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
