/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "Theme.h"

#include <QApplication>
#include <QColor>
#include <QPalette>
#include <QString>

namespace deskflow::gui {

namespace {

QString cssColor(const QColor &color)
{
  return color.name(QColor::HexRgb);
}

QString cssColor(const QColor &color, qreal alpha)
{
  return QStringLiteral("rgba(%1, %2, %3, %4)")
      .arg(color.red())
      .arg(color.green())
      .arg(color.blue())
      .arg(alpha, 0, 'f', 2);
}

QColor mix(const QColor &from, const QColor &to, qreal amount)
{
  return QColor(
      static_cast<int>(from.red() + (to.red() - from.red()) * amount),
      static_cast<int>(from.green() + (to.green() - from.green()) * amount),
      static_cast<int>(from.blue() + (to.blue() - from.blue()) * amount)
  );
}

void setToken(QString &css, const char *key, const QString &value)
{
  css.replace(QLatin1String(key), value);
}

} // namespace

void applyApplicationTheme()
{
  if (!qApp)
    return;

  const QPalette palette = qApp->palette();
  const QColor window = palette.color(QPalette::Window);
  const QColor base = palette.color(QPalette::Base);
  const QColor text = palette.color(QPalette::WindowText);
  const QColor mid = palette.color(QPalette::Mid);
  const QColor accent = palette.color(QPalette::Highlight);
  const QColor onAccent = palette.color(QPalette::HighlightedText);

  QString css = QStringLiteral(R"(
QWidget#topLevelWidget,
QWidget#sidebar {
  background-color: @sidebar@;
}

QWidget#contentArea {
  background-color: @sheet@;
  border: 1px solid @sheetBorder@;
  border-radius: 12px;
}

QMainWindow::separator {
  background-color: @hairline@;
  width: 1px;
  height: 1px;
}

QLabel#lblComputerName {
  font-size: 13pt;
  font-weight: 600;
  padding-left: 2px;
}

QLabel#lblIpAddresses {
  color: @secondary@;
  font-size: 10pt;
  padding-left: 2px;
}

QLabel#sidebarSectionLabel {
  color: @tertiary@;
  font-size: 10pt;
  font-weight: 600;
  padding: 10px 0px 4px 12px;
}

QRadioButton#rbModeServer,
QRadioButton#rbModeClient {
  background-color: transparent;
  border: 1px solid transparent;
  border-radius: 8px;
  padding: 6px 12px;
  font-size: 13pt;
  text-align: left;
}

QRadioButton#rbModeServer::indicator,
QRadioButton#rbModeClient::indicator {
  width: 0px;
  height: 0px;
}

QRadioButton#rbModeServer:hover,
QRadioButton#rbModeClient:hover {
  background-color: @rowHover@;
}

QRadioButton#rbModeServer:checked,
QRadioButton#rbModeClient:checked {
  background-color: @accent@;
  border-color: @accent@;
  color: @onAccent@;
  font-weight: 600;
}

QLabel#lblContentTitle {
  font-size: 20pt;
  font-weight: 600;
}

QLabel#modeTitle,
QLabel#lblServerDesc,
QLabel#lblClientDesc {
  color: @secondary@;
  font-size: 12pt;
}

QLabel#lblNoMode {
  color: @tertiary@;
  font-size: 12pt;
}

QLabel#lblRowServerConfig,
QLabel#lblRowServerExport,
QLabel#lblRowClientConfig,
QLabel#m_pLabelServerName {
  font-size: 12pt;
}

QFrame#serverCard,
QFrame#clientCard {
  background-color: @card@;
  border: 1px solid @cardBorder@;
  border-radius: 10px;
}

QFrame#lineServer,
QFrame#lineClient {
  background-color: @hairline@;
  border: none;
  max-height: 1px;
}

QPushButton#btnAppIcon,
QPushButton#btnAppIcon:hover,
QPushButton#btnAppIcon:pressed {
  border: none;
  background-color: transparent;
  padding: 0px;
}

QPushButton#btnEditName {
  border: none;
  border-radius: 13px;
  background-color: transparent;
  padding: 0px;
}

QPushButton#btnEditName:hover {
  background-color: @rowHover@;
}

QLineEdit#lineEditName,
QComboBox#cbHostname {
  background-color: @field@;
  border: 1px solid @controlBorder@;
  border-radius: 7px;
  padding: 4px 10px;
  font-size: 12pt;
}

QLineEdit#lineEditName:focus,
QComboBox#cbHostname:focus {
  border-color: @accent@;
}

QComboBox#cbHostname::drop-down {
  border: none;
  width: 22px;
}
QPushButton#btnConfigureServer,
QPushButton#btnConfigureClient {
  background-color: transparent;
  border: 1px solid transparent;
  border-radius: 7px;
  color: @accent@;
  font-size: 12pt;
  padding: 2px 10px;
}

QPushButton#btnConfigureServer:hover,
QPushButton#btnConfigureClient:hover {
  background-color: @accentSoft@;
}

QPushButton#btnConfigureServer:pressed,
QPushButton#btnConfigureClient:pressed {
  background-color: @accentSofter@;
}

QPushButton#btnSaveServerConfig,
QPushButton#btnRestartCore {
  background-color: @field@;
  border: 1px solid @controlBorder@;
  border-radius: 15px;
  padding: 0px;
}

QPushButton#btnRestartCore {
  border-radius: 22px;
}

QPushButton#btnSaveServerConfig:hover,
QPushButton#btnRestartCore:hover {
  background-color: @fieldHover@;
}

QPushButton#btnSaveServerConfig:pressed,
QPushButton#btnRestartCore:pressed {
  background-color: @fieldPressed@;
}

QPushButton#btnSaveServerConfig:disabled,
QPushButton#btnRestartCore:disabled,
QPushButton#btnConfigureServer:disabled,
QPushButton#btnConfigureClient:disabled {
  color: @tertiary@;
  border-color: @hairline@;
}

QPushButton#btnToggleCore {
  background-color: @accent@;
  border: 1px solid @accentPressed@;
  border-radius: 22px;
  color: @onAccent@;
  font-size: 14pt;
  font-weight: 600;
  padding: 0px 24px;
  icon-size: 0px;
}

QPushButton#btnToggleCore:hover {
  background-color: @accentHover@;
}

QPushButton#btnToggleCore:pressed {
  background-color: @accentPressed@;
}

QPushButton#btnToggleCore:disabled {
  background-color: @track@;
  border-color: @track@;
  color: @tertiary@;
}

QWidget#logDockTitle {
  background-color: @logTitle@;
  border-top: 1px solid @hairline@;
}

QLabel#logDockTitleLabel {
  color: @secondary@;
  font-size: 10pt;
  font-weight: 600;
  padding-left: 12px;
}

QPushButton#logDockButton,
QWidget#logSearch QPushButton {
  border: none;
  background-color: transparent;
  border-radius: 6px;
}

QPushButton#logDockButton:hover,
QWidget#logSearch QPushButton:hover {
  background-color: @rowHover@;
}

QWidget#logSearch QLineEdit {
  background-color: @field@;
  border: 1px solid @controlBorder@;
  border-radius: 7px;
  padding: 2px 8px;
  font-size: 10pt;
}

QWidget#logDockBody {
  background-color: @consoleBg@;
}

QWidget#logDockBody QPlainTextEdit {
  background-color: @consoleBg@;
  color: @consoleText@;
  border: none;
  padding: 8px 14px;
  selection-background-color: @accent@;
}

QStatusBar#statusBar {
  background-color: @sidebar@;
  border-top: 1px solid @hairline@;
}

QLabel#statusLabel {
  color: @secondary@;
  font-size: 10pt;
  padding-left: 8px;
}

QPushButton#statusButton {
  border: none;
  background-color: transparent;
  border-radius: 6px;
}

QPushButton#statusButton:hover {
  background-color: @rowHover@;
}
)");

  setToken(css, "@sidebar@", cssColor(mix(window, mid, 0.10)));
  setToken(css, "@sheet@", cssColor(base));
  setToken(css, "@sheetBorder@", cssColor(mid, 0.26));
  setToken(css, "@secondary@", cssColor(text, 0.62));
  setToken(css, "@tertiary@", cssColor(text, 0.45));
  setToken(css, "@hairline@", cssColor(mid, 0.32));
  setToken(css, "@controlBorder@", cssColor(mid, 0.58));
  setToken(css, "@rowHover@", cssColor(mid, 0.22));
  setToken(css, "@accent@", cssColor(accent));
  setToken(css, "@onAccent@", cssColor(onAccent));
  setToken(css, "@accentHover@", cssColor(accent.lighter(112)));
  setToken(css, "@accentPressed@", cssColor(accent.darker(112)));
  setToken(css, "@accentSoft@", cssColor(accent, 0.12));
  setToken(css, "@accentSofter@", cssColor(accent, 0.22));
  setToken(css, "@card@", cssColor(mix(window, base, 0.45)));
  setToken(css, "@cardBorder@", cssColor(mid, 0.20));
  setToken(css, "@field@", cssColor(base));
  setToken(css, "@fieldHover@", cssColor(mix(base, mid, 0.12)));
  setToken(css, "@fieldPressed@", cssColor(mix(base, mid, 0.24)));
  setToken(css, "@track@", cssColor(mix(window, mid, 0.30)));
  setToken(css, "@logTitle@", cssColor(mix(window, mid, 0.30)));
  setToken(css, "@consoleBg@", QStringLiteral("#1d1f23"));
  setToken(css, "@consoleText@", QStringLiteral("#d5d9df"));

  qApp->setStyleSheet(css);
}

} // namespace deskflow::gui
