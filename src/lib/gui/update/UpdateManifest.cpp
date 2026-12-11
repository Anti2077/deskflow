/*
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */
#include "UpdateManifest.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QVersionNumber>
#include <cmath>
namespace deskflow::gui::update {
QUrl feedUrl()
{
  return QUrl(QStringLiteral("https://github.com/Anti2077/deskflow/releases/download/fork-preview/update.json"));
}
QString platformKey()
{
#if defined(Q_OS_MACOS) && defined(Q_PROCESSOR_ARM_64)
  return QStringLiteral("macos-arm64");
#elif defined(Q_OS_WIN) && defined(Q_PROCESSOR_X86_64)
  return QStringLiteral("windows-x64");
#else
  return {};
#endif
}
bool validVersion(const QString &version)
{
  static const QRegularExpression re(QStringLiteral("^[0-9]+\\.[0-9]+\\.[0-9]+\\.[0-9]+$"));
  if (!re.match(version).hasMatch() || version.size() > 44)
    return false;
  qsizetype end = 0;
  const auto number = QVersionNumber::fromString(version, &end);
  return end == version.size() && number.segmentCount() == 4;
}
int compareVersions(const QString &left, const QString &right)
{
  return QVersionNumber::compare(QVersionNumber::fromString(left), QVersionNumber::fromString(right));
}
static bool trusted(const QUrl &url, const QString &path)
{
  return url.isValid() && url.scheme() == QStringLiteral("https") && url.host() == QStringLiteral("github.com") &&
         url.userInfo().isEmpty() && url.port(-1) == -1 && !url.hasQuery() && !url.hasFragment() &&
         url.path(QUrl::FullyEncoded) == path;
}
Release parseManifest(const QByteArray &json, const QString &platform, const QString &currentVersion, QString *error)
{
  if (error)
    error->clear();
  auto fail = [error](const QString &why) {
    if (error)
      *error = why;
    return Release{};
  };
  if (json.size() > 1024 * 1024)
    return fail(QStringLiteral("Update manifest is too large."));
  QJsonParseError parseError;
  const auto document = QJsonDocument::fromJson(json, &parseError);
  if (parseError.error != QJsonParseError::NoError || !document.isObject())
    return fail(QStringLiteral("Invalid update manifest."));
  const auto obj = document.object();
  if (obj.value(QStringLiteral("schema")).toInt(-1) != 1 ||
      obj.value(QStringLiteral("channel")).toString() != QStringLiteral("preview"))
    return fail(QStringLiteral("Unsupported update channel or manifest schema."));
  Release release;
  release.version = obj.value(QStringLiteral("version")).toString();
  if (!validVersion(release.version) || !validVersion(currentVersion))
    return fail(QStringLiteral("Invalid four-part fork version."));
  release.notes = obj.value(QStringLiteral("notes")).toString();
  if (release.notes.size() > 32768)
    return fail(QStringLiteral("Release notes are too large."));
  const auto tag = QStringLiteral("anti-v%1").arg(release.version);
  const auto base = QStringLiteral("/Anti2077/deskflow/releases/");
  release.releaseUrl = QUrl(obj.value(QStringLiteral("release_url")).toString());
  if (!trusted(release.releaseUrl, base + QStringLiteral("tag/") + tag))
    return fail(QStringLiteral("Release does not belong to this fork."));
  QString suffix;
  if (platform == QStringLiteral("macos-arm64"))
    suffix = QStringLiteral("macos-arm64.dmg");
  else if (platform == QStringLiteral("windows-x64"))
    suffix = QStringLiteral("windows-x64-setup.exe");
  else
    return fail(QStringLiteral("In-app installation is available for Mac Apple Silicon and Windows x64."));
  release.fileName = QStringLiteral("Deskflow-Anti2077-%1-%2").arg(release.version, suffix);
  const auto asset = obj.value(QStringLiteral("assets")).toObject().value(platform).toObject();
  release.downloadUrl = QUrl(asset.value(QStringLiteral("url")).toString());
  if (asset.value(QStringLiteral("name")).toString() != release.fileName ||
      !trusted(release.downloadUrl, base + QStringLiteral("download/") + tag + '/' + release.fileName))
    return fail(QStringLiteral("Installer does not belong to this fork, version, or platform."));
  const auto digest = asset.value(QStringLiteral("sha256")).toString();
  static const QRegularExpression sha(QStringLiteral("^[0-9a-fA-F]{64}$"));
  if (!sha.match(digest).hasMatch())
    return fail(QStringLiteral("Installer SHA256 is missing or invalid."));
  release.sha256 = QByteArray::fromHex(digest.toLatin1());
  const auto size = asset.value(QStringLiteral("size")).toDouble(-1);
  if (!std::isfinite(size) || size < 1 || size > 1024.0 * 1024 * 1024 || std::floor(size) != size)
    return fail(QStringLiteral("Installer size is missing or outside the allowed range."));
  release.size = static_cast<qint64>(size);
  return release;
}
} // namespace deskflow::gui::update
