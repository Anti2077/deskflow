/*
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */
#include "AccessibilityDialog.h"

#include <QApplication>
#include <QDialogButtonBox>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <utility>

namespace deskflow::gui {

AccessibilityDialog::AccessibilityDialog(AccessibilityActions actions, bool resetOnOpen, QWidget *parent)
    : QDialog(parent),
      m_actions(std::move(actions)),
      m_status(new QLabel(this)),
      m_timer(new QTimer(this))
{
  setWindowTitle(tr("Accessibility permission"));
  setMinimumWidth(440);
  auto *layout = new QVBoxLayout(this);
  auto *instructions = new QLabel(
      tr("Enable Deskflow in System Settings > Privacy & Security > Accessibility. "
         "Keep this window open: Deskflow will continue automatically after permission is granted."),
      this
  );
  instructions->setWordWrap(true);
  layout->addWidget(instructions);
  m_status->setObjectName("permissionStatus");
  m_status->setTextFormat(Qt::PlainText);
  m_status->setWordWrap(true);
  layout->addWidget(m_status);

  // Separate rows keep longer translations usable on small screens.
  auto *settings = new QPushButton(tr("Open System Settings"), this);
  settings->setObjectName("openSettings");
  layout->addWidget(settings);
  auto *retry = new QPushButton(tr("Check again"), this);
  retry->setObjectName("checkPermission");
  layout->addWidget(retry);
  auto *reset = new QPushButton(tr("Clear old Deskflow permission"), this);
  reset->setObjectName("resetPermission");
  layout->addWidget(reset);
  auto *buttons = new QDialogButtonBox(this);
  auto *exit = buttons->addButton(tr("Quit Deskflow"), QDialogButtonBox::RejectRole);
  exit->setObjectName("quitPermission");
  layout->addWidget(buttons);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
  connect(settings, &QPushButton::clicked, this, [this] { m_actions.openSettings(); });
  connect(retry, &QPushButton::clicked, this, &AccessibilityDialog::checkPermission);
  connect(reset, &QPushButton::clicked, this, &AccessibilityDialog::resetPermission);
  m_timer->setInterval(750);
  connect(m_timer, &QTimer::timeout, this, &AccessibilityDialog::checkPermission);
  connect(this, &QDialog::finished, m_timer, &QTimer::stop);
  QTimer::singleShot(0, this, [this, resetOnOpen] {
    if (resetOnOpen)
      resetPermission();
    else if (m_actions.isTrusted())
      accept();
    else
      requestPermission();
  });
}

void AccessibilityDialog::requestPermission()
{
  m_status->setText(tr("Waiting for permission. You do not need to quit or reopen Deskflow."));
  m_actions.requestPermission();
  m_timer->start();
  checkPermission();
}

void AccessibilityDialog::checkPermission()
{
  if (m_actions.isTrusted()) {
    m_timer->stop();
    accept();
  }
}

void AccessibilityDialog::resetPermission()
{
  m_timer->stop();
  const auto error = m_actions.resetPermission();
  if (!error.isEmpty()) {
    m_status->setText(error);
    // Keep checking in case the user repairs the grant directly in System Settings.
    m_timer->start();
    return;
  }
  requestPermission();
}

QString AccessibilityDialog::resetFailedMessage()
{
  return tr(
      "Could not clear the old Deskflow permission. Try again, or remove Deskflow from the Accessibility list "
      "in System Settings and enable it again."
  );
}

QString AccessibilityDialog::recordFailedMessage()
{
  return tr(
      "The permission was cleared, but its update record could not be saved. "
      "Check that your home folder is writable."
  );
}

bool waitForAccessibility(AccessibilityActions actions, bool resetOnOpen)
{
  auto *app = qobject_cast<QApplication *>(QCoreApplication::instance());
  const auto quitOnClose = app->quitOnLastWindowClosed();
  // Closing the only window on acceptance must not queue application shutdown
  // before main() has a chance to construct its main window.
  app->setQuitOnLastWindowClosed(false);
  AccessibilityDialog dialog(std::move(actions), resetOnOpen);
  const auto granted = dialog.exec() == QDialog::Accepted;
  app->setQuitOnLastWindowClosed(quitOnClose);
  return granted;
}

} // namespace deskflow::gui
