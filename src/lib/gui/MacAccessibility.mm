/*
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */
#include "MacAccessibility.h"
#include "dialogs/AccessibilityDialog.h"

#include <ApplicationServices/ApplicationServices.h>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QSaveFile>
#include <QUrl>
#include <utility>

namespace deskflow::gui {

bool ensureMacAccessibility(const QString &version, const QString &previousVersion)
{
  const auto target = QDir::cleanPath(QCoreApplication::applicationDirPath() + "/../..");
  // Shared with the update helper. Include the install path so a second copy
  // cannot accidentally consume the first copy's receipt.
  const auto receiptPath = QDir::homePath() + "/Library/Logs/Deskflow/accessibility-reset-version";
  const auto receipt = (version + '\n' + target + '\n').toUtf8();
  QFile recorded(receiptPath);
  const bool alreadyReset = recorded.open(QIODevice::ReadOnly) && recorded.readAll() == receipt;
  recorded.close();
  // Bridge updates performed by an older helper that did not clear permission.
  // Once completed, ordinary launches of this version never reset permission.
  const bool resetOnOpen = !previousVersion.isEmpty() && previousVersion != version && !alreadyReset;
  if (!resetOnOpen && AXIsProcessTrusted())
    return true;

  AccessibilityActions actions;
  actions.isTrusted = [] { return AXIsProcessTrusted(); };
  actions.requestPermission = [] {
    const void *keys[] = {kAXTrustedCheckOptionPrompt};
    const void *values[] = {kCFBooleanTrue};
    auto options = CFDictionaryCreate(nullptr, keys, values, 1, nullptr, nullptr);
    AXIsProcessTrustedWithOptions(options);
    CFRelease(options);
  };
  actions.openSettings = [] {
    QDesktopServices::openUrl(QUrl("x-apple.systempreferences:com.apple.preference.security?Privacy_Accessibility"));
  };
  actions.resetPermission = [receiptPath, receipt] {
    QProcess reset;
    reset.start("/usr/bin/tccutil", {"reset", "Accessibility", "org.deskflow.deskflow"});
    if (!reset.waitForFinished(5000) || reset.exitStatus() != QProcess::NormalExit || reset.exitCode() != 0) {
      reset.kill();
      reset.waitForFinished(1000);
      return AccessibilityDialog::resetFailedMessage();
    }
    QDir().mkpath(QFileInfo(receiptPath).absolutePath());
    QSaveFile file(receiptPath);
    if (!file.open(QIODevice::WriteOnly) || file.write(receipt) != receipt.size() || !file.commit()) {
      return AccessibilityDialog::recordFailedMessage();
    }
    return QString();
  };
  return waitForAccessibility(std::move(actions), resetOnOpen);
}

} // namespace deskflow::gui
