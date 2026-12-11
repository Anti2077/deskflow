/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "UpdateDialog.h"

#include "common/Constants.h"
#include "common/VersionInfo.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>

#include <limits>

using deskflow::gui::update::Release;
using deskflow::gui::update::UpdateManager;

UpdateDialog::UpdateDialog(UpdateManager *manager, QWidget *parent) : QDialog(parent), m_manager(manager)
{
  // 非模态：状态变化不会打断主窗口，用户可以随时关闭后重新打开同一个窗口。
  setModal(false);
  setSizeGripEnabled(false);

  auto *layout = new QVBoxLayout(this);

  m_lblCurrent = new QLabel(this);
  m_lblCurrent->setTextFormat(Qt::PlainText);
  layout->addWidget(m_lblCurrent);

  m_lblStatus = new QLabel(this);
  m_lblStatus->setTextFormat(Qt::PlainText);
  m_lblStatus->setWordWrap(true);
  layout->addWidget(m_lblStatus);

  m_lblVersion = new QLabel(this);
  m_lblVersion->setTextFormat(Qt::PlainText);
  m_lblVersion->setWordWrap(true);
  layout->addWidget(m_lblVersion);

  // 更新说明始终按纯文本显示，不渲染清单中的 HTML。
  m_notes = new QPlainTextEdit(this);
  m_notes->setReadOnly(true);
  m_notes->setLineWrapMode(QPlainTextEdit::WidgetWidth);
  m_notes->setMinimumHeight(140);
  layout->addWidget(m_notes);

  m_progress = new QProgressBar(this);
  m_progress->setVisible(false);
  layout->addWidget(m_progress);

  auto *buttons = new QHBoxLayout();
  m_btnCheck = new QPushButton(this);
  m_btnDownload = new QPushButton(this);
  m_btnCancel = new QPushButton(this);
  m_btnInstall = new QPushButton(this);
  m_btnClose = new QPushButton(this);
  m_btnInstall->setDefault(false);
  m_btnClose->setDefault(true);
  buttons->addWidget(m_btnCheck);
  buttons->addWidget(m_btnDownload);
  buttons->addWidget(m_btnCancel);
  buttons->addWidget(m_btnInstall);
  buttons->addStretch();
  buttons->addWidget(m_btnClose);
  layout->addLayout(buttons);

  connect(m_btnCheck, &QPushButton::clicked, this, &UpdateDialog::checkForUpdates);
  connect(m_btnDownload, &QPushButton::clicked, this, &UpdateDialog::requestDownload);
  connect(m_btnCancel, &QPushButton::clicked, this, &UpdateDialog::cancel);
  connect(m_btnInstall, &QPushButton::clicked, this, &UpdateDialog::requestInstall);
  connect(m_btnClose, &QPushButton::clicked, this, &QDialog::close);

  if (m_manager) {
    connect(m_manager, &UpdateManager::stateChanged, this, [this](State) { refresh(); });
    connect(m_manager, &UpdateManager::updateAvailable, this, &UpdateDialog::applyRelease);
    connect(m_manager, &UpdateManager::upToDate, this, [this] {
      m_checked = true;
      m_errorMessage.clear();
      refresh();
    });
    connect(m_manager, &UpdateManager::error, this, [this](const QString &message) {
      m_errorMessage = message;
      refresh();
    });
    connect(m_manager, &UpdateManager::downloadProgress, this, &UpdateDialog::setProgress);
    connect(m_manager, &UpdateManager::packageReady, this, [this](const QString &) { refresh(); });
    connect(m_manager, &UpdateManager::installationStarted, this, [this] {
      // 安装助手已经启动：只更新界面，保存设置、停止核心与退出由 MainWindow 负责。
      m_btnCheck->setEnabled(false);
      m_btnDownload->setEnabled(false);
      m_btnCancel->setEnabled(false);
      m_btnInstall->setEnabled(false);
      m_lblStatus->setText(tr("The installer has started. %1 will close now.").arg(kAppName));
    });
  }

  updateText();
  refresh();
}

void UpdateDialog::checkForUpdates()
{
  if (!m_manager) {
    return;
  }

  const auto state = m_manager->state();
  // 正在检查/下载时不打断；已下载并校验完成的安装包不会被重新检查丢弃。
  if (state == State::Checking || state == State::Downloading || state == State::Ready) {
    return;
  }

  m_errorMessage.clear();
  m_checked = false;
  m_manager->check();
}

void UpdateDialog::requestDownload()
{
  if (!m_manager) {
    return;
  }

  m_errorMessage.clear();
  m_progress->setValue(0);
  m_manager->download();
}

void UpdateDialog::requestInstall()
{
  if (!m_manager) {
    return;
  }

  m_errorMessage.clear();
  // 只有用户明确点击"安装并重启"才会走到这里。
  m_btnInstall->setEnabled(false);
  m_lblStatus->setText(tr("Starting the installer..."));

  if (!m_manager->startInstallation()) {
    // 启动失败：当前程序保持运行，错误信息由 error 信号显示。
    refresh();
  }
}

void UpdateDialog::cancel()
{
  if (!m_manager) {
    return;
  }

  m_manager->cancel();
}

void UpdateDialog::applyRelease(const Release &release)
{
  m_checked = true;
  m_errorMessage.clear();

  m_lblVersion->setText(tr("New version: %1 (%2)").arg(release.version, QLocale().formattedDataSize(release.size)));
  m_notes->setPlainText(release.notes);
  refresh();
}

void UpdateDialog::setProgress(qint64 received, qint64 total)
{
  if (total > 0) {
    m_progress->setMaximum(static_cast<int>(qMin<qint64>(total, std::numeric_limits<int>::max())));
    m_progress->setValue(static_cast<int>(qMin<qint64>(received, std::numeric_limits<int>::max())));
  } else {
    m_progress->setMaximum(0);
  }

  if (total > 0) {
    m_lblStatus->setText(tr("Downloading the update... %1 of %2")
                             .arg(QLocale().formattedDataSize(received), QLocale().formattedDataSize(total)));
  } else {
    m_lblStatus->setText(tr("Downloading the update..."));
  }
}

void UpdateDialog::refresh()
{
  if (!m_manager) {
    m_lblStatus->setText(tr("Updates are not available in this build."));
    m_lblVersion->setVisible(false);
    m_notes->setVisible(false);
    m_progress->setVisible(false);
    m_btnCheck->setEnabled(false);
    m_btnDownload->setEnabled(false);
    m_btnCancel->setEnabled(false);
    m_btnInstall->setEnabled(false);
    return;
  }

  const auto state = m_manager->state();
  const auto &release = m_manager->release();
  const bool hasRelease = !release.version.isEmpty();

  m_lblVersion->setVisible(hasRelease);
  m_notes->setVisible(hasRelease);
  if (hasRelease) {
    m_lblVersion->setText(tr("New version: %1 (%2)").arg(release.version, QLocale().formattedDataSize(release.size)));
    m_notes->setPlainText(release.notes);
  } else {
    m_lblVersion->clear();
    m_notes->clear();
  }

  m_progress->setVisible(state == State::Downloading);

  // 状态变化只刷新按钮，绝不自动下载、安装或退出。
  m_btnCheck->setEnabled(state == State::Idle || state == State::Available || state == State::Error);
  m_btnDownload->setEnabled((state == State::Available || state == State::Error) && hasRelease);
  m_btnCancel->setEnabled(state == State::Checking || state == State::Downloading);
  m_btnInstall->setEnabled(state == State::Ready);

  switch (state) {
  case State::Idle:
    if (m_checked) {
      m_lblStatus->setText(tr("This branch has no newer version."));
    } else {
      m_lblStatus->setText(tr("Press \"Check for updates\" to look for a newer version of this branch."));
    }
    break;
  case State::Checking:
    m_lblStatus->setText(tr("Checking this branch for updates..."));
    break;
  case State::Available:
    m_lblStatus->setText(tr("A newer version of this branch is available."));
    break;
  case State::Downloading:
    m_lblStatus->setText(tr("Downloading the update..."));
    break;
  case State::Ready:
    m_lblStatus->setText(tr("The update has been downloaded and verified. Press \"Install and restart\" to install it.")
    );
    break;
  case State::Error:
    m_lblStatus->setText(m_errorMessage.isEmpty() ? tr("The update could not be completed.") : m_errorMessage);
    break;
  }
  // Installation startup errors leave a verified package in Ready for retry.
  if (state == State::Ready && !m_errorMessage.isEmpty())
    m_lblStatus->setText(m_errorMessage);
}

void UpdateDialog::changeEvent(QEvent *event)
{
  QDialog::changeEvent(event);
  if (event->type() == QEvent::LanguageChange) {
    updateText();
    refresh();
  }
}

void UpdateDialog::updateText()
{
  setWindowTitle(tr("Software update"));
  m_lblCurrent->setText(tr("Installed version: %1").arg(kVersion));
  m_btnCheck->setText(tr("Check for updates"));
  m_btnDownload->setText(tr("Download update"));
  m_btnCancel->setText(tr("Cancel"));
  m_btnInstall->setText(tr("Install and restart"));
  m_btnClose->setText(tr("Close"));
}
