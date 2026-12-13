/*
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */
#include "UpdateManager.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <utility>
namespace deskflow::gui::update {
static QNetworkRequest request(const QUrl &url)
{
  QNetworkRequest r(url);
  r.setTransferTimeout(30000);
  r.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
  r.setRawHeader("User-Agent", "Deskflow-Anti2077-Updater/1");
  r.setRawHeader("Cache-Control", "no-cache");
  return r;
}
UpdateManager::UpdateManager(
    QString currentVersion, QObject *parent, QNetworkAccessManager *network, QString cacheDirectory, QString platform
)
    : QObject(parent),
      m_currentVersion(std::move(currentVersion)),
      m_platform(std::move(platform)),
      m_cache(std::move(cacheDirectory)),
      m_network(network ? network : new QNetworkAccessManager(this))
{
  if (m_cache.isEmpty())
    m_cache = QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/fork-updates";
  qRegisterMetaType<Release>();
}
void UpdateManager::setState(State state)
{
  if (m_state != state) {
    m_state = state;
    Q_EMIT stateChanged(state);
  }
}
void UpdateManager::fail(const QString &message)
{
  auto reply = m_reply;
  m_reply.clear();
  if (reply) {
    reply->abort();
    reply->deleteLater();
  }
  if (m_file) {
    m_file->cancelWriting();
    m_file.reset();
  }
  m_manifest.clear();
  setState(State::Error);
  Q_EMIT error(message);
}
void UpdateManager::cancel()
{
  auto reply = m_reply;
  m_reply.clear();
  if (reply) {
    reply->abort();
    reply->deleteLater();
  }
  if (m_file) {
    m_file->cancelWriting();
    m_file.reset();
  }
  m_manifest.clear();
  setState(m_release.version.isEmpty() ? State::Idle : (m_packagePath.isEmpty() ? State::Available : State::Ready));
}
void UpdateManager::check()
{
  if (m_reply || m_state == State::Ready)
    return;
  m_release = {};
  m_packagePath.clear();
  m_manifest.clear();
  setState(State::Checking);
  auto reply = m_network->get(request(feedUrl()));
  m_reply = reply;
  reply->setReadBufferSize(64 * 1024);
  connect(reply, &QNetworkReply::readyRead, this, [this, reply] {
    if (m_reply != reply)
      return;
    m_manifest += reply->read(1024 * 1024 + 1 - m_manifest.size());
    if (m_manifest.size() > 1024 * 1024)
      fail(tr("Update manifest is too large."));
  });
  connect(reply, &QNetworkReply::finished, this, [this, reply] {
    if (m_reply != reply)
      return;
    m_manifest += reply->read(1024 * 1024 + 1 - m_manifest.size());
    const auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (reply->error() != QNetworkReply::NoError || status != 200) {
      fail(
          status == 404 ? tr("No update has been published for this fork yet.")
                        : tr("Could not check this fork for updates.")
      );
      return;
    }
    QString problem;
    const auto release = parseManifest(m_manifest, m_platform, m_currentVersion, &problem);
    m_reply.clear();
    reply->deleteLater();
    m_manifest.clear();
    if (!problem.isEmpty()) {
      fail(problem);
      return;
    }
    if (compareVersions(release.version, m_currentVersion) <= 0) {
      setState(State::Idle);
      Q_EMIT upToDate();
      return;
    }
    m_release = release;
    setState(State::Available);
    Q_EMIT updateAvailable(m_release);
  });
}
void UpdateManager::download()
{
  if (m_reply || m_release.version.isEmpty())
    return;
  if (!QDir().mkpath(m_cache)) {
    fail(tr("Cannot create update download directory."));
    return;
  }
  m_packagePath.clear();
  m_file = std::make_unique<QSaveFile>(QDir(m_cache).filePath(m_release.fileName));
  m_file->setDirectWriteFallback(false);
  if (!m_file->open(QIODevice::WriteOnly)) {
    fail(tr("Cannot save the update installer."));
    return;
  }
  m_hash.reset();
  m_received = 0;
  setState(State::Downloading);
  auto reply = m_network->get(request(m_release.downloadUrl));
  m_reply = reply;
  reply->setReadBufferSize(64 * 1024);
  connect(reply, &QNetworkReply::readyRead, this, [this, reply] { consumeDownload(reply); });
  connect(reply, &QNetworkReply::finished, this, [this, reply] {
    if (m_reply != reply)
      return;
    consumeDownload(reply);
    if (m_reply != reply)
      return;
    const auto status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (reply->error() != QNetworkReply::NoError || status != 200) {
      fail(tr("Installer download failed."));
      return;
    }
    if (m_received != m_release.size || m_hash.result() != m_release.sha256) {
      fail(tr("Installer size or SHA256 did not match. The update was not installed."));
      return;
    }
    const auto path = m_file->fileName();
    if (!m_file->commit()) {
      fail(tr("Could not finish saving the installer."));
      return;
    }
    m_file.reset();
    m_reply.clear();
    reply->deleteLater();
    m_packagePath = path;
    setState(State::Ready);
    Q_EMIT packageReady(path);
  });
}
void UpdateManager::consumeDownload(QNetworkReply *reply)
{
  if (m_reply != reply || !m_file)
    return;
  while (reply->bytesAvailable() > 0) {
    const auto bytes = reply->read(64 * 1024);
    if (bytes.isEmpty())
      break;
    m_received += bytes.size();
    if (m_received > m_release.size) {
      fail(tr("Installer is larger than the published size."));
      return;
    }
    if (m_file->write(bytes) != bytes.size()) {
      fail(tr("Could not write the installer."));
      return;
    }
    m_hash.addData(bytes);
    Q_EMIT downloadProgress(m_received, m_release.size);
  }
}
bool UpdateManager::verifyPackage(QString *problem) const
{
  QFile file(m_packagePath);
  if (m_packagePath.isEmpty() || !file.open(QIODevice::ReadOnly) || file.size() != m_release.size) {
    *problem = tr("The verified installer is missing or has changed.");
    return false;
  }
  QCryptographicHash hash(QCryptographicHash::Sha256);
  if (!hash.addData(&file) || hash.result() != m_release.sha256) {
    *problem = tr("Installer verification failed. Download it again.");
    return false;
  }
  return true;
}
bool UpdateManager::startInstallation()
{
  QString problem;
  if (m_state != State::Ready) {
    Q_EMIT error(tr("Download and verify an update first."));
    return false;
  }
  if (!verifyPackage(&problem)) {
    m_packagePath.clear();
    fail(problem); // Enable download retry when the cached file was changed.
    return false;
  }
  bool launched = false;
#if defined(Q_OS_WIN)
  // Keep the existing install directory, including installations upgraded from
  // the December input test. The Inno installer preserves settings.
  launched = QProcess::startDetached(
      m_packagePath, {"/SILENT", "/CLOSEAPPLICATIONS", "/NORESTART",
                      "/DIR=" + QDir::toNativeSeparators(QCoreApplication::applicationDirPath())}
  );
#elif defined(Q_OS_MACOS)
  const auto bin = QDir(QCoreApplication::applicationDirPath());
  const auto target = QDir::cleanPath(bin.absoluteFilePath("../.."));
  const auto helper = bin.filePath("deskflow-updater");
  QProcess preflight;
  preflight.start("/bin/sh", {helper, "--preflight", "--target", target});
  if (!preflight.waitForFinished(10000) || preflight.exitStatus() != QProcess::NormalExit ||
      preflight.exitCode() != 0) {
    Q_EMIT error(tr("Move Deskflow to a writable Applications folder before updating. The current app was kept."));
    return false;
  }
  // Run outside the bundle being replaced; only system tools are used by it.
  QTemporaryDir staging(QDir(m_cache).filePath("helper-XXXXXX"));
  const auto copiedHelper = staging.filePath("deskflow-updater");
  if (!staging.isValid() || !QFile::copy(helper, copiedHelper)) {
    Q_EMIT error(tr("Could not prepare the update installer. The current app was kept."));
    return false;
  }
  launched = QProcess::startDetached(
      "/bin/sh",
      {copiedHelper, "--package", m_packagePath, "--sha256", QString::fromLatin1(m_release.sha256.toHex()), "--version",
       m_release.version, "--pid", QString::number(QCoreApplication::applicationPid()), "--target", target}
  );
  if (launched)
    staging.setAutoRemove(false);
#else
  Q_EMIT error(tr("Installation is supported on Mac Apple Silicon and Windows x64."));
  return false;
#endif
  if (!launched) {
    Q_EMIT error(tr("Could not start the update installer. The current app was kept."));
    return false;
  }
  Q_EMIT installationStarted();
  return true;
}
} // namespace deskflow::gui::update
