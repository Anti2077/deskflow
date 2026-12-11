/*
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */
#pragma once
#include "UpdateManifest.h"
#include <QCryptographicHash>
#include <QObject>
#include <QPointer>
#include <QSaveFile>
#include <memory>
class QNetworkAccessManager;
class QNetworkReply;
namespace deskflow::gui::update {
class UpdateManager : public QObject
{
  Q_OBJECT
public:
  enum class State
  {
    Idle,
    Checking,
    Available,
    Downloading,
    Ready,
    Error
  };
  Q_ENUM(State)
  explicit UpdateManager(
      QString currentVersion, QObject *parent = nullptr, QNetworkAccessManager *network = nullptr,
      QString cacheDirectory = {}, QString platform = platformKey()
  );
  State state() const
  {
    return m_state;
  }
  const Release &release() const
  {
    return m_release;
  }
  QString packagePath() const
  {
    return m_packagePath;
  }
  // Caller explicitly asks to install. On success stop the sharing core and
  // quit the GUI when installationStarted is emitted; the helper waits for exit.
  bool startInstallation();
public Q_SLOTS:
  void check();
  void download();
  void cancel();
Q_SIGNALS:
  void stateChanged(deskflow::gui::update::UpdateManager::State state);
  void updateAvailable(const deskflow::gui::update::Release &release);
  void upToDate();
  void error(const QString &message);
  void downloadProgress(qint64 received, qint64 total);
  void packageReady(const QString &path);
  void installationStarted();

private:
  void setState(State state);
  void fail(const QString &message);
  void consumeDownload(QNetworkReply *reply);
  bool verifyPackage(QString *error) const;
  QString m_currentVersion, m_platform, m_cache, m_packagePath;
  QNetworkAccessManager *m_network;
  QPointer<QNetworkReply> m_reply;
  std::unique_ptr<QSaveFile> m_file;
  QCryptographicHash m_hash{QCryptographicHash::Sha256};
  QByteArray m_manifest;
  Release m_release;
  qint64 m_received = 0;
  State m_state = State::Idle;
};
} // namespace deskflow::gui::update
Q_DECLARE_METATYPE(deskflow::gui::update::UpdateManager::State)
