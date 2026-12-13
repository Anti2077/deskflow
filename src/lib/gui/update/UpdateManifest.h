/*
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */
#pragma once
#include <QByteArray>
#include <QMetaType>
#include <QString>
#include <QUrl>
namespace deskflow::gui::update {
struct Release
{
  QString version, notes, fileName;
  QUrl releaseUrl, downloadUrl;
  QByteArray sha256;
  qint64 size = 0;
};
QUrl feedUrl();
QString platformKey();
bool validVersion(const QString &version);
int compareVersions(const QString &left, const QString &right);
Release parseManifest(const QByteArray &json, const QString &platform, const QString &currentVersion, QString *error);
} // namespace deskflow::gui::update
Q_DECLARE_METATYPE(deskflow::gui::update::Release)
