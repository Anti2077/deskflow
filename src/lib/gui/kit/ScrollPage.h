/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

class QStackedWidget;
class QWidget;

namespace deskflow::gui::kit {

/**
 * @brief Put a stacked page inside a frameless scroll area, keeping its place in the stack.
 * Settings pages can be taller than the dialog, without this Qt squeezes their rows to zero height.
 */
void wrapPageInScrollArea(QStackedWidget *stack, QWidget *page);

/**
 * @brief The widget a page occupies inside its stack: the scroll area when wrapped, the page itself otherwise.
 */
QWidget *hostOf(QWidget *page);

/**
 * @brief The settings page shown by a stack widget, unwrapping the scroll area when there is one.
 */
QWidget *pageOf(QWidget *stackWidget);

} // namespace deskflow::gui::kit
