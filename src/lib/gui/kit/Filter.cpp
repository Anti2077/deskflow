/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "Filter.h"

#include <QAbstractButton>
#include <QGroupBox>
#include <QLabel>
#include <QString>
#include <QWidget>

namespace deskflow::gui::kit {

namespace {

const char *const kRowPrefix = "kitRow";
const char *const kHiddenFlag = "kitFilterHidden";

bool isRow(const QWidget *widget)
{
  return widget->objectName().startsWith(QLatin1String(kRowPrefix));
}

bool hasGroupAbove(const QWidget *widget, const QWidget *page)
{
  for (auto *parent = widget->parentWidget(); parent && parent != page; parent = parent->parentWidget()) {
    if (qobject_cast<QGroupBox *>(parent))
      return true;
  }
  return false;
}

QString textsOf(QWidget *widget)
{
  QString text;
  const auto labels = widget->findChildren<QLabel *>();
  for (const auto *label : labels)
    text += label->text() + QLatin1Char(' ');
  const auto buttons = widget->findChildren<QAbstractButton *>();
  for (const auto *button : buttons)
    text += button->text() + QLatin1Char(' ');
  const auto groups = widget->findChildren<QGroupBox *>();
  for (const auto *group : groups)
    text += group->title() + QLatin1Char(' ');
  return text;
}

void showUnit(QWidget *unit, bool visible)
{
  const bool hiddenByFilter = unit->property(kHiddenFlag).toBool();

  if (visible) {
    if (hiddenByFilter) {
      unit->setVisible(true);
      unit->setProperty(kHiddenFlag, false);
    }
    return;
  }

  if (!unit->isHidden()) {
    unit->setVisible(false);
    unit->setProperty(kHiddenFlag, true);
  }
}

} // namespace

void applyFilter(QWidget *page, const QString &text)
{
  if (!page)
    return;

  const QString query = text.trimmed();
  const bool showAll = query.isEmpty();

  const auto widgets = page->findChildren<QWidget *>();
  for (auto *widget : widgets) {
    if (!isRow(widget))
      continue;
    showUnit(widget, showAll || textsOf(widget).contains(query, Qt::CaseInsensitive));
  }

  const auto groups = page->findChildren<QGroupBox *>();
  for (auto *group : groups) {
    if (hasGroupAbove(group, page))
      continue;

    if (showAll) {
      showUnit(group, true);
      continue;
    }

    bool rowVisible = false;
    const auto children = group->findChildren<QWidget *>();
    for (const auto *child : children) {
      if (isRow(child) && !child->isHidden()) {
        rowVisible = true;
        break;
      }
    }

    const bool matches = rowVisible || group->title().contains(query, Qt::CaseInsensitive) ||
                         textsOf(group).contains(query, Qt::CaseInsensitive);
    showUnit(group, matches);
  }
}

} // namespace deskflow::gui::kit
