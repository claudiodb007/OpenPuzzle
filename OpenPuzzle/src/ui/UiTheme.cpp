#include "UiTheme.hpp"
#include <QApplication>
#include <QFontDatabase>
#include <QStyleFactory>

namespace openpuzzle::ui {
void initializeDesktopAppearance(){
 static bool initialized=false;if(initialized)return;initialized=true;
 QApplication::setStyle(QStyleFactory::create("Fusion"));
 for(const auto* file:{":/fonts/DejaVuSans.ttf",":/fonts/DejaVuSans-Bold.ttf",":/fonts/DejaVuSansMono.ttf"})QFontDatabase::addApplicationFont(QString::fromLatin1(file));
 QApplication::setFont(QFont(QStringLiteral("DejaVu Sans"),10));
}

QString themeCode(UiTheme theme) {
  return theme == UiTheme::Dark ? "dark" : "light";
}

UiTheme themeFromCode(const QString& code) {
  return code == "dark"
      ? UiTheme::Dark
      : UiTheme::Light;
}

QString themeStyleSheet(UiTheme theme) {
  const bool dark = theme == UiTheme::Dark;

  const QString background = dark ? "#080b10" : "#f4f6fa";
  const QString panel = dark ? "#10151d" : "#ffffff";
  const QString panelSoft = dark ? "#171d27" : "#f7f8fc";
  const QString border = dark ? "#29313d" : "#e0e5ed";
  const QString text = dark ? "#f5f1e7" : "#182235";
  const QString muted = dark ? "#a6adba" : "#68738a";
  const QString input = dark ? "#0c1118" : "#ffffff";
  const QString accent = dark ? "#e3b23c" : "#bd8616";
  const QString accentHover = dark ? "#f0c45b" : "#a97410";
  const QString accentText = dark ? "#111318" : "#ffffff";
  const QString secondary = dark ? "#222a36" : "#e9edf5";
  const QString danger = "#b91c1c";
  const QString dangerText = "#ffffff";
  const QString controlBorder = dark ? "#728096" : "#68738a";
  const QString controlHover = dark ? "#344155" : "#dbe3f0";

  return QString(R"(
    QMainWindow {
      background: %1;
      color: %2;
      font-size: 15px;
    }
    QWidget {
      font-family: "DejaVu Sans";
      background: transparent;
      color: %2;
      font-size: 15px;
    }
    QDialog, QMessageBox {
      background: %8;
      color: %2;
    }
    QMessageBox QPushButton {
      background: %5;
      color: %2;
      border: 1px solid %3;
      min-width: 80px;
    }
    QMessageBox QPushButton:hover,
    QMessageBox QPushButton:focus {
      border-color: %11;
    }
    QWidget#PageBackground,
    QWidget#PageContent,
    QWidget#PageViewport,
    QScrollArea#PageScrollArea {
      background: %1;
    }
    QLabel#LogoPlate {
      background: #080a0d;
      border: 1px solid %3;
      border-radius: 13px;
      padding: 3px;
    }
    QLabel#Title {
      font-size: 30px;
      font-weight: 700;
      color: %2;
    }
    QLabel#Subtitle, QLabel#VersionLabel, QLabel#FormLabel {
      color: %4;
    }
    QLabel#Subtitle { font-size: 13px; }
    QLabel#VersionLabel {
      font-size: 12px;
      font-weight: 650;
    }
    QLabel#FormLabel {
      font-size: 12px;
      font-weight: 600;
    }
    QLabel#CardTitle {
      font-size: 17px;
      font-weight: 650;
    }
    QLabel#SlotTitle {
      color: %11;
      font-size: 15px;
      font-weight: 700;
    }
    QLabel#ThermalBadge {
      background: %5;
      border-radius: 11px;
      color: %2;
      font-size: 11px;
      font-weight: 700;
      padding: 4px 9px;
    }
    QLabel#ThermalBadge[thermalState="normal"] {
      background: #15803d;
      color: #ffffff;
    }
    QLabel#ThermalBadge[thermalState="warning"] {
      background: #b45309;
      color: #ffffff;
    }
    QLabel#ThermalBadge[thermalState="critical"],
    QLabel#ThermalBadge[thermalState="invalid"] {
      background: #b91c1c;
      color: #ffffff;
    }
    QFrame#ThermalAlertBanner {
      background: %9;
      border: 1px solid %3;
      border-radius: 10px;
    }
    QFrame#ThermalAlertBanner[thermalAlertLevel="warning"] {
      background: #78350f;
      border-color: #d97706;
    }
    QFrame#ThermalAlertBanner[thermalAlertLevel="critical"] {
      background: #7f1d1d;
      border-color: #ef4444;
    }
    QFrame#ThermalAlertBanner[thermalAlertLevel="invalid"] {
      background: #581c87;
      border-color: #a855f7;
    }
    QLabel#ThermalAlertTitle {
      color: #ffffff;
      font-size: 16px;
      font-weight: 750;
    }
    QLabel#ThermalAlertMessage {
      color: #ffffff;
      font-size: 13px;
    }
    QLabel#StatusBadge {
      background: %14;
      border-radius: 13px;
      color: %15;
      font-weight: 650;
      min-width: 96px;
      padding: 6px 12px;
    }
    QLabel#StatusBadge[active="true"] {
      background: %6;
      color: %7;
    }
    QLabel#StatusBadge[identityUnavailable="true"],
    QLabel#StatusBadge[statusUnavailable="true"],
    QLabel#RuntimeIdentityBadge {
      background: #b45309;
      color: #ffffff;
    }
    QLabel#RuntimeIdentityBadge {
      border-radius: 11px;
      font-size: 11px;
      font-weight: 700;
      padding: 4px 9px;
    }
    QFrame#Card {
      background: %8;
      border: 1px solid %3;
      border-radius: 12px;
      padding: 12px;
    }
    QFrame#Metric {
      background: %9;
      border: 1px solid %3;
      border-radius: 8px;
    }
    QFrame#SlotCard {
      background: %8;
      border: 1px solid %3;
      border-radius: 10px;
    }
    QLabel#MetricName {
      color: %4;
      font-size: 11px;
      font-weight: 650;
    }
    QLabel#MetricValue {
      color: %2;
      font-size: 14px;
      font-weight: 700;
    }
    QComboBox, QSpinBox, QDoubleSpinBox, QLineEdit, QPlainTextEdit {
      background: %10;
      color: %2;
      border: 1px solid %3;
      border-radius: 7px;
      padding: 8px;
      selection-background-color: %11;
    }
    QCheckBox { spacing: 8px; }
    QCheckBox:disabled { color: %4; }
    QCheckBox::indicator {
      width: 17px;
      height: 17px;
      border: 1px solid %16;
      border-radius: 3px;
      background: %10;
    }
    QCheckBox::indicator:hover,
    QCheckBox:focus::indicator { border-color: %11; }
    QCheckBox::indicator:checked {
      background: %11;
      border-color: %16;
      image: url(:/controls/check.xpm);
    }
    QCheckBox::indicator:disabled { background: %5; }
    QCheckBox::indicator:checked:disabled { background: #cda85a; }
    QComboBox, QSpinBox, QDoubleSpinBox { padding-right: 31px; }
    QComboBox::drop-down {
      subcontrol-origin: border;
      subcontrol-position: top right;
      width: 25px;
      border: 0;
      border-left: 1px solid %16;
      border-top-right-radius: 7px;
      border-bottom-right-radius: 7px;
      background: %5;
    }
    QComboBox::down-arrow {
      image: url(:/controls/down%18.xpm);
      width: 9px;
      height: 5px;
    }
    QSpinBox::up-button, QDoubleSpinBox::up-button,
    QSpinBox::down-button, QDoubleSpinBox::down-button {
      subcontrol-origin: border;
      width: 25px;
      border: 0;
      border-left: 1px solid %16;
      background: %5;
    }
    QSpinBox::up-button, QDoubleSpinBox::up-button {
      subcontrol-position: top right;
      border-bottom: 1px solid %3;
      border-top-right-radius: 7px;
    }
    QSpinBox::down-button, QDoubleSpinBox::down-button {
      subcontrol-position: bottom right;
      border-bottom-right-radius: 7px;
    }
    QComboBox::drop-down:hover,
    QSpinBox::up-button:hover, QDoubleSpinBox::up-button:hover,
    QSpinBox::down-button:hover, QDoubleSpinBox::down-button:hover {
      background: %17;
    }
    QSpinBox::up-arrow, QDoubleSpinBox::up-arrow {
      image: url(:/controls/up%18.xpm);
      width: 9px;
      height: 5px;
    }
    QSpinBox::down-arrow, QDoubleSpinBox::down-arrow {
      image: url(:/controls/down%18.xpm);
      width: 9px;
      height: 5px;
    }
    QComboBox QAbstractItemView {
      background: %8;
      color: %2;
      selection-background-color: %11;
    }
    QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus, QLineEdit:focus {
      border: 1px solid %11;
    }
    QPushButton {
      background: %5;
      color: %2;
      border: 1px solid %16;
      border-radius: 8px;
      font-weight: 650;
      padding: 9px 16px;
    }
    QPushButton:hover:enabled { background: %17; }
    QPushButton:focus:enabled { border-color: %11; }
    QPushButton:disabled {
      background: %5;
      color: %4;
      border-color: %3;
    }
    QPushButton#PrimaryButton {
      background: %11;
      color: %12;
    }
    QPushButton#PrimaryButton:hover { background: %13; }
    QPushButton#SecondaryButton {
      background: %5;
      color: %2;
    }
    QPushButton#SafeStopButton {
      background: #b45309;
      color: #ffffff;
      border: 1px solid #d97706;
    }
    QPushButton#SafeStopButton:hover {
      background: #d97706;
      border-color: #f59e0b;
    }
    QPushButton#DangerButton {
      background: %14;
      color: %15;
    }
    QPushButton#ToolButton {
      background: %9;
      color: %2;
      border: 1px solid %3;
      text-align: left;
      padding: 11px 14px;
    }
    QPushButton#ToolButton:hover {
      border: 1px solid %11;
      color: %11;
    }
    QPushButton#PrimaryButton:disabled,
    QPushButton#SecondaryButton:disabled,
    QPushButton#SafeStopButton:disabled,
    QPushButton#DangerButton:disabled,
    QPushButton#ToolButton:disabled {
      background: %5;
      color: %4;
      border-color: %3;
    }
    QPlainTextEdit {
      font-family: "DejaVu Sans Mono", monospace;
    }
    QTabWidget#DetailsTabs::pane {
      background: %8;
      border: 1px solid %3;
      border-radius: 8px;
      top: -1px;
    }
    QTabBar::tab {
      background: %9;
      color: %4;
      border: 1px solid %3;
      padding: 8px 16px;
    }
    QTabBar::tab:selected {
      background: %8;
      color: %11;
      border-bottom-color: %8;
    }
    QScrollBar:vertical {
      background: %8;
      border: 0;
      width: 12px;
      margin: 0;
    }
    QScrollBar::handle:vertical {
      background: %5;
      border-radius: 5px;
      min-height: 30px;
    }
    QScrollBar::handle:vertical:hover {
      background: %11;
    }
    QScrollBar::add-line:vertical,
    QScrollBar::sub-line:vertical,
    QScrollBar::add-page:vertical,
    QScrollBar::sub-page:vertical {
      background: transparent;
      border: 0;
      height: 0;
    }
    QLabel#diskSpace {
      color: %2;
      background: %5;
      padding: 3px 9px;
      border-radius: 5px;
      font-size: 13px;
      font-weight: 600;
    }
    QLabel#diskSpace[lowSpace="true"] {
      background: %14;
      color: %15;
    }
    QStatusBar {
      background: %8;
      color: %4;
    }
  )")
      .arg(background)
      .arg(text)
      .arg(border)
      .arg(muted)
      .arg(secondary)
      .arg("#15803d")
      .arg("#ffffff")
      .arg(panel)
      .arg(panelSoft)
      .arg(input)
      .arg(accent)
      .arg(accentText)
      .arg(accentHover)
      .arg(danger)
      .arg(dangerText)
      .arg(controlBorder)
      .arg(controlHover)
      .arg(dark ? "-dark" : "");
}

} // namespace openpuzzle::ui
