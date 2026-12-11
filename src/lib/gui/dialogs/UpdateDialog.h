/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QDialog>

#include "update/UpdateManager.h"

class QLabel;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;

/**
 * @brief 本分支更新窗口：检查更新、显示纯文本更新说明、下载、取消/重试，
 *        只有用户明确点击"安装并重启"后才调用 UpdateManager::startInstallation()。
 *
 * 该窗口不会自行安装或退出：安装启动后的保存设置、停止核心与退出由 MainWindow 处理。
 */
class UpdateDialog : public QDialog
{
  Q_OBJECT

public:
  explicit UpdateDialog(deskflow::gui::update::UpdateManager *manager, QWidget *parent = nullptr);

  /**
   * @brief 手动检查本分支更新，不受启动自动检查偏好影响。
   *        正在检查或下载时不会打断当前操作；已下载并校验完成的安装包不会被丢弃。
   */
  void checkForUpdates();

protected:
  void changeEvent(QEvent *event) override;

private:
  using Release = deskflow::gui::update::Release;
  using State = deskflow::gui::update::UpdateManager::State;

  void updateText();
  void refresh();
  void applyRelease(const Release &release);
  void setProgress(qint64 received, qint64 total);

  void requestDownload();
  void requestInstall();
  void cancel();

  deskflow::gui::update::UpdateManager *m_manager = nullptr;
  QLabel *m_lblCurrent = nullptr;
  QLabel *m_lblStatus = nullptr;
  QLabel *m_lblVersion = nullptr;
  QPlainTextEdit *m_notes = nullptr;
  QProgressBar *m_progress = nullptr;
  QPushButton *m_btnCheck = nullptr;
  QPushButton *m_btnDownload = nullptr;
  QPushButton *m_btnCancel = nullptr;
  QPushButton *m_btnInstall = nullptr;
  QPushButton *m_btnClose = nullptr;
  QString m_errorMessage;
  bool m_checked = false;
};
