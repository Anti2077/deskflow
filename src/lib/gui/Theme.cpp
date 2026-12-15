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

const char *const kStyleSheet = R"CSS(
QDialog,
QMainWindow {
  background-color: @window@;
}

QWidget#kitSidebar {
  background-color: @sidebar@;
  border-right: 1px solid @border@;
}

QWidget#kitSidebarNav {
  background-color: transparent;
}

QLabel#kitNavSection {
  color: @muted@;
  font-size: 11px;
  font-weight: 600;
  padding: 14px 12px 4px 12px;
}

QPushButton#kitNavItem {
  background-color: transparent;
  border: none;
  border-radius: 9px;
  color: @text@;
  font-size: 13px;
  padding: 0px 12px;
  text-align: left;
}

QPushButton#kitNavItem:hover {
  background-color: @hover@;
}

QPushButton#kitNavItem:checked {
  background-color: @accentSoft@;
  color: @text@;
  font-weight: 600;
}

QPushButton#kitNavItem:disabled {
  color: @muted@;
}

QLabel#kitPageTitle {
  font-size: 21px;
  font-weight: 700;
}

QLabel#kitPageDescription,
QLabel#kitRowDescription,
QLabel#kitCardDescription {
  color: @muted@;
  font-size: 12px;
}

QLabel#kitCardTitle,
QLabel#kitRowTitle {
  font-size: 13px;
  font-weight: 600;
}

QLabel#kitSectionLabel {
  color: @muted@;
  font-size: 11px;
  font-weight: 600;
}

QFrame#kitCard,
QFrame#modeCard,
QFrame#serverOptions,
QFrame#clientOptions {
  background-color: @card@;
  border: 1px solid @border@;
  border-radius: 14px;
}

QFrame#kitCardFlat {
  background-color: transparent;
  border: none;
}

QFrame#kitSeparator,
QFrame#serverSeparator,
QFrame#clientSeparator {
  background-color: @border@;
  border: none;
  max-height: 1px;
}

QWidget#kitRow {
  background-color: transparent;
}

QWidget#kitRowHeader {
  background-color: transparent;
}

QPushButton#kitPrimary {
  background-color: @accent@;
  border: 1px solid @accentPressed@;
  border-radius: 10px;
  color: @onAccent@;
  font-size: 14px;
  font-weight: 600;
  padding: 8px 22px;
}

QPushButton#kitPrimary:hover {
  background-color: @accentHover@;
}

QPushButton#kitPrimary:pressed {
  background-color: @accentPressed@;
}

QPushButton#kitPrimary:disabled {
  background-color: @track@;
  border-color: @track@;
  color: @muted@;
}

QPushButton#kitSecondary {
  background-color: @card@;
  border: 1px solid @border@;
  border-radius: 10px;
  color: @text@;
  padding: 6px 14px;
}

QPushButton#kitSecondary:hover {
  background-color: @hover@;
}

QPushButton#kitSecondary:pressed {
  background-color: @pressed@;
}

QPushButton#kitSecondary:disabled {
  color: @muted@;
  border-color: @border@;
}

QPushButton#kitQuiet {
  background-color: transparent;
  border: none;
  border-radius: 8px;
  padding: 4px 8px;
}

QPushButton#kitQuiet:hover {
  background-color: @hover@;
}

QPushButton#kitLink {
  background-color: transparent;
  border: none;
  border-radius: 8px;
  color: @accent@;
  padding: 4px 10px;
  text-align: left;
}

QPushButton#kitLink:hover {
  background-color: @accentSoft@;
}

QPushButton#kitDanger {
  background-color: transparent;
  border: 1px solid @dangerBorder@;
  border-radius: 10px;
  color: @danger@;
  padding: 6px 14px;
}

QPushButton#kitDanger:hover {
  background-color: @dangerSoft@;
}

QWidget#kitSegmented {
  background-color: @track@;
  border-radius: 10px;
}

QRadioButton#kitSegment {
  background-color: transparent;
  border: 1px solid transparent;
  border-radius: 8px;
  color: @muted@;
  font-size: 13px;
  padding: 6px 18px;
}

QRadioButton#kitSegment::indicator {
  width: 0px;
  height: 0px;
}

QRadioButton#kitSegment:hover {
  color: @text@;
}

QRadioButton#kitSegment:checked {
  background-color: @card@;
  border: 1px solid @border@;
  color: @text@;
  font-weight: 600;
}

QLineEdit#kitSearch {
  background-color: @card@;
  border: 1px solid @border@;
  border-radius: 9px;
  padding: 4px 10px;
}

QLineEdit#kitSearch:focus {
  border-color: @accent@;
}

QLabel#kitStatusPillRunning {
  background-color: @successSoft@;
  border-radius: 9px;
  color: @success@;
  font-size: 12px;
  font-weight: 600;
  padding: 3px 10px;
}

QLabel#kitStatusPillStopped {
  background-color: @track@;
  border-radius: 9px;
  color: @muted@;
  font-size: 12px;
  font-weight: 600;
  padding: 3px 10px;
}

QLabel#kitStatusPillWarning {
  background-color: @warningSoft@;
  border-radius: 9px;
  color: @warning@;
  font-size: 12px;
  font-weight: 600;
  padding: 3px 10px;
}

QGroupBox {
  background-color: @card@;
  border: 1px solid @border@;
  border-radius: 14px;
  font-weight: 600;
  margin-top: 18px;
  padding: 14px;
}

QGroupBox::title {
  left: 14px;
  padding: 0px 6px;
  subcontrol-origin: margin;
}

QWidget#logDockTitle {
  background-color: @sidebar@;
  border-top: 1px solid @border@;
}

QLabel#logDockTitleLabel {
  color: @muted@;
  font-size: 11px;
  font-weight: 600;
  padding-left: 12px;
}

QPushButton#logDockButton,
QWidget#logSearch QPushButton {
  background-color: transparent;
  border: none;
  border-radius: 6px;
}

QPushButton#logDockButton:hover,
QWidget#logSearch QPushButton:hover {
  background-color: @hover@;
}

QWidget#logSearch QLineEdit {
  background-color: @card@;
  border: 1px solid @border@;
  border-radius: 7px;
  padding: 2px 8px;
}

QWidget#logDockBody,
QWidget#logDockBody QAbstractScrollArea,
QWidget#logDockBody QPlainTextEdit,
QWidget#logDockBody QTextEdit {
  background-color: @consoleBg@;
  border: none;
  color: @consoleText@;
}

QWidget#statusBar {
  background-color: @sidebar@;
  border-top: 1px solid @border@;
}

QLabel#statusLabel {
  color: @muted@;
  font-size: 12px;
}

QPushButton#statusButton {
  background-color: transparent;
  border: none;
  border-radius: 7px;
  color: @text@;
  padding: 3px 8px;
}

QPushButton#statusButton:hover {
  background-color: @hover@;
}

QLineEdit,
QComboBox,
QPlainTextEdit,
QTextEdit {
  background-color: @card@;
  border: 1px solid @border@;
  border-radius: 8px;
  padding: 3px 8px;
  selection-background-color: @accent@;
}

QLineEdit:focus,
QComboBox:focus {
  border-color: @accent@;
}

QLineEdit:disabled,
QComboBox:disabled {
  color: @muted@;
}

QComboBox::drop-down {
  border: none;
  width: 22px;
}

QListWidget {
  background-color: @card@;
  border: 1px solid @border@;
  border-radius: 10px;
  padding: 4px;
}

QListWidget::item {
  border-radius: 6px;
  padding: 5px 8px;
}

QListWidget::item:selected {
  background-color: @accentSoft@;
  color: @text@;
}

QPushButton {
  border-radius: 8px;
  padding: 5px 12px;
}

QDialogButtonBox QPushButton {
  min-width: 84px;
}

QScrollBar:vertical {
  background: transparent;
  width: 10px;
  margin: 2px 0px;
}

QScrollBar::handle:vertical {
  background: @border@;
  border-radius: 4px;
  min-height: 32px;
  margin: 0px 2px;
}

QScrollBar::handle:vertical:hover {
  background: @muted@;
}

QScrollBar::add-line:vertical,
QScrollBar::sub-line:vertical {
  height: 0px;
  border: none;
  background: transparent;
}

QScrollBar::add-page:vertical,
QScrollBar::sub-page:vertical {
  background: transparent;
}

QScrollBar:horizontal {
  background: transparent;
  height: 10px;
  margin: 0px 2px;
}

QScrollBar::handle:horizontal {
  background: @border@;
  border-radius: 4px;
  min-width: 32px;
  margin: 2px 0px;
}

QScrollBar::handle:horizontal:hover {
  background: @muted@;
}

QScrollBar::add-line:horizontal,
QScrollBar::sub-line:horizontal {
  width: 0px;
  border: none;
  background: transparent;
}

QScrollBar::add-page:horizontal,
QScrollBar::sub-page:horizontal {
  background: transparent;
}

QScrollArea {
  background-color: transparent;
  border: none;
}

QScrollArea > QWidget > QWidget {
  background-color: transparent;
}

QTabWidget::pane {
  border: none;
}

QLabel#lblDialogTitle,
QLabel#lblContentTitle {
  font-size: 21px;
  font-weight: 700;
}

QLabel#lblContentSubtitle,
QLabel#lblNoMode,
QLabel#lblIpAddresses,
QLabel#lblServerDesc,
QLabel#lblServerExportDesc,
QLabel#lblClientDesc,
QLabel#lblClientConfigDesc {
  color: @muted@;
  font-size: 12px;
}

QLabel#lblComputerName {
  font-size: 16px;
  font-weight: 700;
}

QLabel#modeTitle,
QLabel#lblRowServerConfig,
QLabel#lblRowServerExport,
QLabel#lblRowClientHost,
QLabel#lblRowClientConfig {
  font-size: 13px;
  font-weight: 600;
}

QLabel#sidebarSectionLabel {
  color: @muted@;
  font-size: 11px;
  font-weight: 600;
  padding: 10px 12px 2px 12px;
}

QPushButton#btnToggleCore {
  background-color: @accent@;
  border: 1px solid @accentPressed@;
  border-radius: 12px;
  color: @onAccent@;
  font-size: 14px;
  font-weight: 600;
  icon-size: 0px;
  padding: 0px 22px;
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
  color: @muted@;
}

QPushButton#btnRestartCore,
QPushButton#btnSaveServerConfig {
  background-color: @card@;
  border: 1px solid @border@;
  border-radius: 23px;
  padding: 0px;
}

QPushButton#btnRestartCore:hover,
QPushButton#btnSaveServerConfig:hover {
  background-color: @hover@;
}

QPushButton#btnRestartCore:pressed,
QPushButton#btnSaveServerConfig:pressed {
  background-color: @pressed@;
}

QPushButton#btnRestartCore:disabled,
QPushButton#btnSaveServerConfig:disabled {
  border-color: @border@;
  color: @muted@;
}

QPushButton#btnConfigureServer,
QPushButton#btnConfigureClient,
QPushButton#btnOpenSettings,
QPushButton#btnCheckUpdates,
QPushButton#btnAbout {
  background-color: transparent;
  border: none;
  border-radius: 8px;
  color: @accent@;
  padding: 6px 10px;
  text-align: left;
}

QPushButton#btnConfigureServer:hover,
QPushButton#btnConfigureClient:hover,
QPushButton#btnOpenSettings:hover,
QPushButton#btnCheckUpdates:hover,
QPushButton#btnAbout:hover {
  background-color: @accentSoft@;
}

QPushButton#btnConfigureServer:disabled,
QPushButton#btnConfigureClient:disabled,
QPushButton#btnOpenSettings:disabled,
QPushButton#btnCheckUpdates:disabled,
QPushButton#btnAbout:disabled {
  color: @muted@;
}

QPushButton#btnAppIcon,
QPushButton#btnAppIcon:hover,
QPushButton#btnAppIcon:pressed,
QPushButton#btnEditName {
  background-color: transparent;
  border: none;
  padding: 0px;
}

QPushButton#btnEditName {
  border-radius: 14px;
}

QPushButton#btnEditName:hover {
  background-color: @hover@;
}

QToolTip {
  background-color: @card@;
  border: 1px solid @border@;
  color: @text@;
  padding: 4px 8px;
}
)CSS";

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
  const QColor card = palette.color(QPalette::Base);
  const QColor text = palette.color(QPalette::WindowText);
  const QColor accent = palette.color(QPalette::Highlight);
  const QColor onAccent = palette.color(QPalette::HighlightedText);

  const QColor sidebar = mix(window, text, 0.04);
  const QColor border = mix(window, text, 0.16);
  const QColor muted = mix(window, text, 0.55);
  const QColor hover = mix(window, text, 0.07);
  const QColor pressed = mix(window, text, 0.13);
  const QColor track = mix(window, text, 0.10);
  const QString accentSoft = cssColor(accent, 0.16);
  const QColor accentHover = mix(accent, QColor(Qt::white), 0.12);
  const QColor accentPressed = mix(accent, QColor(Qt::black), 0.14);
  const QColor danger = mix(QColor(0xd64545), window, 0.10);
  const QString dangerBorder = cssColor(danger, 0.45);
  const QString dangerSoft = cssColor(danger, 0.12);
  const QColor success = mix(QColor(0x2f9e5f), window, 0.10);
  const QString successSoft = cssColor(success, 0.16);
  const QColor warning = mix(QColor(0xc2812a), window, 0.10);
  const QString warningSoft = cssColor(warning, 0.16);

  QString css = QString::fromUtf8(kStyleSheet);

  setToken(css, "@window@", cssColor(window));
  setToken(css, "@card@", cssColor(card));
  setToken(css, "@sidebar@", cssColor(sidebar));
  setToken(css, "@text@", cssColor(text));
  setToken(css, "@muted@", cssColor(muted));
  setToken(css, "@border@", cssColor(border));
  setToken(css, "@hover@", cssColor(hover));
  setToken(css, "@pressed@", cssColor(pressed));
  setToken(css, "@track@", cssColor(track));
  setToken(css, "@accent@", cssColor(accent));
  setToken(css, "@onAccent@", cssColor(onAccent));
  setToken(css, "@accentSoft@", accentSoft);
  setToken(css, "@accentHover@", cssColor(accentHover));
  setToken(css, "@accentPressed@", cssColor(accentPressed));
  setToken(css, "@danger@", cssColor(danger));
  setToken(css, "@dangerBorder@", dangerBorder);
  setToken(css, "@dangerSoft@", dangerSoft);
  setToken(css, "@success@", cssColor(success));
  setToken(css, "@successSoft@", successSoft);
  setToken(css, "@warning@", cssColor(warning));
  setToken(css, "@warningSoft@", warningSoft);
  setToken(css, "@consoleBg@", QStringLiteral("#1d1f23"));
  setToken(css, "@consoleText@", QStringLiteral("#d5d9df"));

  qApp->setStyleSheet(css);
}

} // namespace deskflow::gui
