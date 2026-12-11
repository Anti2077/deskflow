/*
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */
#include "dialogs/UpdateDialog.h"
#include "update/UpdateManager.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPushButton>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <cstring>
using namespace deskflow::gui::update;
const QByteArray payload("fixture installer bytes, never executed");
QJsonObject manifest(QString version = "1.27.0.36")
{
  const auto name = "Deskflow-Anti2077-" + version + "-windows-x64-setup.exe";
  return {
      {"schema", 1},
      {"channel", "preview"},
      {"version", version},
      {"notes", "<b>plain text</b>"},
      {"release_url", "https://github.com/Anti2077/deskflow/releases/tag/anti-v" + version},
      {"assets",
       QJsonObject{
           {"windows-x64",
            QJsonObject{
                {"name", name},
                {"url", "https://github.com/Anti2077/deskflow/releases/download/anti-v" + version + "/" + name},
                {"size", payload.size()},
                {"sha256", QString::fromLatin1(QCryptographicHash::hash(payload, QCryptographicHash::Sha256).toHex())}
            }}
       }}
  };
}
struct Response
{
  QByteArray bytes;
  int status = 200;
  bool stall = false;
};
class Reply : public QNetworkReply
{
  QByteArray data;
  qint64 offset = 0;

public:
  Reply(QNetworkRequest request, Response response, QObject *parent) : QNetworkReply(parent), data(response.bytes)
  {
    setRequest(request);
    setUrl(request.url());
    setOperation(QNetworkAccessManager::GetOperation);
    setAttribute(QNetworkRequest::HttpStatusCodeAttribute, response.status);
    open(QIODevice::ReadOnly | QIODevice::Unbuffered);
    if (!response.stall)
      QTimer::singleShot(0, this, [this] {
        Q_EMIT readyRead();
        if (!isFinished()) {
          setFinished(true);
          Q_EMIT finished();
        }
      });
  }
  void abort() override
  {
    if (!isFinished()) {
      setFinished(true);
      setError(OperationCanceledError, "cancelled");
      Q_EMIT finished();
    }
  }
  qint64 bytesAvailable() const override
  {
    return data.size() - offset + QNetworkReply::bytesAvailable();
  }
  bool isSequential() const override
  {
    return true;
  }

protected:
  qint64 readData(char *out, qint64 maximum) override
  {
    auto count = qMin(maximum, data.size() - offset);
    if (count <= 0)
      return -1;
    std::memcpy(out, data.constData() + offset, size_t(count));
    offset += count;
    return count;
  }
};
class Network : public QNetworkAccessManager
{
public:
  QList<Response> responses;
  QList<QUrl> urls;

protected:
  QNetworkReply *createRequest(Operation, const QNetworkRequest &r, QIODevice *) override
  {
    urls.append(r.url());
    return new Reply(r, responses.isEmpty() ? Response{{}, 500, false} : responses.takeFirst(), this);
  }
};
class ForkUpdaterTests : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void versionOrdering()
  {
    QVERIFY(validVersion("1.27.0.35"));
    QVERIFY(!validVersion("1.27.0"));
    QVERIFY(!validVersion("1.27.0.36-beta"));
    QVERIFY(compareVersions("1.27.0.36", "1.27.0.35") > 0);
    QVERIFY(compareVersions("1.27.0.100", "1.27.0.99") > 0);
    QVERIFY(compareVersions("1.27.0.9", "1.27.0.35") < 0);
  }
  void rejectsWrongRepository()
  {
    auto obj = manifest();
    obj["release_url"] = "https://github.com/deskflow/deskflow/releases/tag/anti-v1.27.0.36";
    QString error;
    parseManifest(QJsonDocument(obj).toJson(), "windows-x64", "1.27.0.35", &error);
    QVERIFY(!error.isEmpty());
  }
  void rejectsAssets_data()
  {
    QTest::addColumn<QString>("field");
    QTest::addColumn<QVariant>("value");
    QTest::newRow("foreign URL") << QString("url") << QVariant("https://example.com/installer.exe");
    QTest::newRow("username trick") << QString("url") << QVariant("https://github.com@example.com/a.exe");
    QTest::newRow("missing hash") << QString("sha256") << QVariant("");
    QTest::newRow("oversize") << QString("size") << QVariant(2.0 * 1024 * 1024 * 1024);
    QTest::newRow("empty") << QString("size") << QVariant(0);
    QTest::newRow("fraction") << QString("size") << QVariant(1.5);
    QTest::newRow("platform mismatch") << QString("name") << QVariant("linux.deb");
  }
  void rejectsAssets()
  {
    QFETCH(QString, field);
    QFETCH(QVariant, value);
    auto obj = manifest();
    auto assets = obj["assets"].toObject();
    auto asset = assets["windows-x64"].toObject();
    asset[field] = QJsonValue::fromVariant(value);
    assets["windows-x64"] = asset;
    obj["assets"] = assets;
    QString error;
    parseManifest(QJsonDocument(obj).toJson(), "windows-x64", "1.27.0.35", &error);
    QVERIFY(!error.isEmpty());
  }
  void rejectsMalformedAndOversized()
  {
    QString error;
    parseManifest("{broken", "windows-x64", "1.27.0.35", &error);
    QVERIFY(!error.isEmpty());
    parseManifest(QByteArray(1024 * 1024 + 1, 'x'), "windows-x64", "1.27.0.35", &error);
    QVERIFY(!error.isEmpty());
    parseManifest(QJsonDocument(manifest()).toJson(), "linux", "1.27.0.35", &error);
    QVERIFY(!error.isEmpty());
  }
  void verifiedDownloadAndTamper()
  {
    Network network;
    QTemporaryDir cache;
    network.responses = {{QJsonDocument(manifest()).toJson()}, {payload}};
    UpdateManager manager("1.27.0.35", nullptr, &network, cache.path(), "windows-x64");
    QSignalSpy started(&manager, &UpdateManager::installationStarted);
    QSignalSpy available(&manager, &UpdateManager::updateAvailable);
    manager.check();
    QTRY_COMPARE(manager.state(), UpdateManager::State::Available);
    QCOMPARE(available.count(), 1);
    QCOMPARE(network.urls.first(), feedUrl());
    manager.download();
    QTRY_COMPARE(manager.state(), UpdateManager::State::Ready);
    QCOMPARE(started.count(), 0);
    manager.check();
    QCOMPARE(network.urls.size(), 2); // cannot discard a verified package
    QFile file(manager.packagePath());
    QVERIFY(file.open(QIODevice::ReadWrite));
    QCOMPARE(file.readAll(), payload);
    file.seek(0);
    file.write("x");
    file.close();
    QVERIFY(!manager.startInstallation());
    QCOMPARE(started.count(), 0);
    QCOMPARE(manager.state(), UpdateManager::State::Error);
    network.responses.append({payload});
    manager.download();
    QTRY_COMPARE(manager.state(), UpdateManager::State::Ready);
  }
  void rejectsBadDownload_data()
  {
    QTest::addColumn<QByteArray>("body");
    QTest::addColumn<int>("status");
    QTest::newRow("hash") << QByteArray(payload.size(), 'x') << 200;
    QTest::newRow("truncated") << QByteArray("short") << 200;
    QTest::newRow("too large") << QByteArray(payload.size() + 1, 'x') << 200;
    QTest::newRow("HTTP error") << payload << 500;
  }
  void rejectsBadDownload()
  {
    QFETCH(QByteArray, body);
    QFETCH(int, status);
    Network network;
    QTemporaryDir cache;
    network.responses = {{QJsonDocument(manifest()).toJson()}, {body, status}};
    UpdateManager manager("1.27.0.35", nullptr, &network, cache.path(), "windows-x64");
    QSignalSpy ready(&manager, &UpdateManager::packageReady);
    manager.check();
    QTRY_COMPARE(manager.state(), UpdateManager::State::Available);
    manager.download();
    QTRY_COMPARE(manager.state(), UpdateManager::State::Error);
    QCOMPARE(ready.count(), 0);
    QVERIFY(manager.packagePath().isEmpty());
    QVERIFY(QDir(cache.path()).entryList(QDir::Files).isEmpty());
  }
  void cancelAndRetry()
  {
    Network network;
    QTemporaryDir cache;
    network.responses = {{{}, 200, true}, {QJsonDocument(manifest()).toJson()}, {{}, 200, true}, {payload}};
    UpdateManager manager("1.27.0.35", nullptr, &network, cache.path(), "windows-x64");
    manager.check();
    QCOMPARE(manager.state(), UpdateManager::State::Checking);
    manager.cancel();
    QCOMPARE(manager.state(), UpdateManager::State::Idle);
    manager.check();
    QTRY_COMPARE(manager.state(), UpdateManager::State::Available);
    manager.download();
    QCOMPARE(manager.state(), UpdateManager::State::Downloading);
    manager.cancel();
    QCOMPARE(manager.state(), UpdateManager::State::Available);
    manager.download();
    QTRY_COMPARE(manager.state(), UpdateManager::State::Ready);
  }
  void noDowngrade_data()
  {
    QTest::addColumn<QString>("version");
    QTest::newRow("same") << QString("1.27.0.35");
    QTest::newRow("older") << QString("1.27.0.34");
  }
  void noDowngrade()
  {
    QFETCH(QString, version);
    Network network;
    QTemporaryDir cache;
    network.responses = {{QJsonDocument(manifest(version)).toJson()}};
    UpdateManager manager("1.27.0.35", nullptr, &network, cache.path(), "windows-x64");
    QSignalSpy done(&manager, &UpdateManager::upToDate);
    manager.check();
    QTRY_COMPARE(done.count(), 1);
    QCOMPARE(manager.state(), UpdateManager::State::Idle);
    manager.download();
    QCOMPARE(network.urls.size(), 1);
  }
  void notPublished()
  {
    Network network;
    QTemporaryDir cache;
    network.responses = {{{}, 404}};
    UpdateManager manager("1.27.0.35", nullptr, &network, cache.path(), "windows-x64");
    QSignalSpy errors(&manager, &UpdateManager::error);
    manager.check();
    QTRY_COMPARE(manager.state(), UpdateManager::State::Error);
    QVERIFY(errors.first().first().toString().contains("No update"));
  }
  void dialogDoesNotAutomaticallyInstall()
  {
    Network network;
    QTemporaryDir cache;
    network.responses = {{QJsonDocument(manifest()).toJson()}, {payload}};
    UpdateManager manager("1.27.0.35", nullptr, &network, cache.path(), "windows-x64");
    UpdateDialog dialog(&manager);
    QSignalSpy started(&manager, &UpdateManager::installationStarted);
    dialog.checkForUpdates();
    QTRY_COMPARE(manager.state(), UpdateManager::State::Available);
    QCOMPARE(network.urls.size(), 1);
    QCOMPARE(started.count(), 0);
    manager.download();
    QTRY_COMPARE(manager.state(), UpdateManager::State::Ready);
    QCOMPARE(network.urls.size(), 2);
    QCOMPARE(started.count(), 0);
    dialog.checkForUpdates();
    QCOMPARE(network.urls.size(), 2);
  }
};
QTEST_MAIN(ForkUpdaterTests)
#include "updater_tests.moc"
