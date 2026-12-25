// Copyright (C) 2026 mhlicq <mhlicq@163.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef THEME_MANAGER_H
#define THEME_MANAGER_H

#include <QString>
#include <QColor>

enum class AppLang {
    ZhCN = 0,
    EnUS = 1
};

enum class AppTheme {
    ClassicLight = 0,     // 风格 A: 经典 Wireshark 亮白
    WiresharkDark = 1,    // 风格 B: Wireshark 4 暗黑工程
    AzureIndustrial = 2,  // 风格 C: 工业清爽蓝灰
    CompactNavy = 3       // 风格 D: 深蓝顶栏高密度版
};

struct ThemePalette {
    bool isDark = false;
    QString name;
    QString key;

    // General UI colors
    QString labelAccent;
    QString labelDst;
    QString labelSrc;
    QString labelType;
    QString labelPayload;
    QString labelMuted;

    // Dat banner
    QString datBannerBg;
    QString datBannerBorder;
    QString datBannerFg;

    // Packet table row tints (Wireshark protocol coloring)
    QColor rowFpga;
    QColor rowIpv4;
    QColor rowArp;
    QColor rowPtp;
    QColor rowBcast;
    QColor rowDefault;
    QColor rowFg;
    QColor macSrcFg;
    QColor macDstFg;
    QColor macBcastFg;
    QColor etherTypeFg;

    // Hex viewer colors
    QString hexBg;
    QString hexFg;
    QString hexOffset;
    QString hexBorder;
    QString hexDstFg;
    QString hexSrcFg;
    QString hexTypeFg;
    QString hexHlBg;
    QString hexHlFg;
    QString hexSep;
    QString hexInfoFg;

    // Status bar colors
    QString statusDriverFg;
    QString statusRxFg;
    QString statusTxFg;
    QString statusLiveFg;
    QString statusLiveActiveFg;
    QString statusRateFg;
    QString statusErrFg;
};

inline AppTheme themeFromKey(const QString &key)
{
    if (key == "wireshark-dark") return AppTheme::WiresharkDark;
    if (key == "azure-industrial") return AppTheme::AzureIndustrial;
    if (key == "compact-navy") return AppTheme::CompactNavy;
    return AppTheme::ClassicLight;
}

inline QString themeToKey(AppTheme theme)
{
    switch (theme) {
    case AppTheme::WiresharkDark: return "wireshark-dark";
    case AppTheme::AzureIndustrial: return "azure-industrial";
    case AppTheme::CompactNavy: return "compact-navy";
    case AppTheme::ClassicLight:
    default: return "classic-light";
    }
}

inline ThemePalette getThemePalette(AppTheme theme)
{
    ThemePalette p;
    switch (theme) {
    case AppTheme::WiresharkDark:
        p.isDark = true;
        p.name = "Wireshark 4 暗黑工程";
        p.key = "wireshark-dark";
        p.labelAccent = "#3ea0e6";
        p.labelDst = "#e5b84b";
        p.labelSrc = "#5cb3f5";
        p.labelType = "#4ec990";
        p.labelPayload = "#b695f8";
        p.labelMuted = "#8f96a3";
        p.datBannerBg = "#1e2a38";
        p.datBannerBorder = "#2d8fd5";
        p.datBannerFg = "#7cc4f8";
        p.rowFpga = QColor("#1f3326");
        p.rowIpv4 = QColor("#222b3d");
        p.rowArp = QColor("#362e1e");
        p.rowPtp = QColor("#2e243a");
        p.rowBcast = QColor("#382722");
        p.rowDefault = QColor("#232529");
        p.rowFg = QColor("#e2e6ec");
        p.macSrcFg = QColor("#66b8ff");
        p.macDstFg = QColor("#dce0e6");
        p.macBcastFg = QColor("#f5c451");
        p.etherTypeFg = QColor("#5cd69d");
        p.hexBg = "#1b1d20";
        p.hexFg = "#dce0e6";
        p.hexOffset = "#768092";
        p.hexBorder = "#393c43";
        p.hexDstFg = "#f5c451";
        p.hexSrcFg = "#66b8ff";
        p.hexTypeFg = "#5cd69d";
        p.hexHlBg = "#1e5b8c";
        p.hexHlFg = "#ffffff";
        p.hexSep = "#555a66";
        p.hexInfoFg = "#8f96a3";
        p.statusDriverFg = "#4ec990";
        p.statusRxFg = "#5cd69d";
        p.statusTxFg = "#f5c451";
        p.statusLiveFg = "#8f96a3";
        p.statusLiveActiveFg = "#4ec990";
        p.statusRateFg = "#dce0e6";
        p.statusErrFg = "#f87171";
        break;

    case AppTheme::AzureIndustrial:
        p.isDark = false;
        p.name = "工业清爽蓝灰";
        p.key = "azure-industrial";
        p.labelAccent = "#1d5fa7";
        p.labelDst = "#b45309";
        p.labelSrc = "#1d5fa7";
        p.labelType = "#047857";
        p.labelPayload = "#6d28d9";
        p.labelMuted = "#526880";
        p.datBannerBg = "#e8f2fc";
        p.datBannerBorder = "#1d5fa7";
        p.datBannerFg = "#164880";
        p.rowFpga = QColor("#eaf7f0");
        p.rowIpv4 = QColor("#edf3ff");
        p.rowArp = QColor("#fdf5e4");
        p.rowPtp = QColor("#f4effe");
        p.rowBcast = QColor("#fef0e8");
        p.rowDefault = QColor("#ffffff");
        p.rowFg = QColor("#182738");
        p.macSrcFg = QColor("#15539e");
        p.macDstFg = QColor("#182738");
        p.macBcastFg = QColor("#b45309");
        p.etherTypeFg = QColor("#046c4e");
        p.hexBg = "#fafcff";
        p.hexFg = "#1e293b";
        p.hexOffset = "#5d7693";
        p.hexBorder = "#b8c9dc";
        p.hexDstFg = "#b45309";
        p.hexSrcFg = "#1d5fa7";
        p.hexTypeFg = "#047857";
        p.hexHlBg = "#1d5fa7";
        p.hexHlFg = "#ffffff";
        p.hexSep = "#9fb3c8";
        p.hexInfoFg = "#526880";
        p.statusDriverFg = "#047857";
        p.statusRxFg = "#047857";
        p.statusTxFg = "#b45309";
        p.statusLiveFg = "#526880";
        p.statusLiveActiveFg = "#047857";
        p.statusRateFg = "#182738";
        p.statusErrFg = "#dc2626";
        break;

    case AppTheme::CompactNavy:
        p.isDark = false;
        p.name = "深蓝顶栏高密度版";
        p.key = "compact-navy";
        p.labelAccent = "#0284c7";
        p.labelDst = "#b45309";
        p.labelSrc = "#0369a1";
        p.labelType = "#047857";
        p.labelPayload = "#6d28d9";
        p.labelMuted = "#4b5563";
        p.datBannerBg = "#e0f2fe";
        p.datBannerBorder = "#0284c7";
        p.datBannerFg = "#0c4a6e";
        p.rowFpga = QColor("#e6f6ec");
        p.rowIpv4 = QColor("#edf2ff");
        p.rowArp = QColor("#fef6d8");
        p.rowPtp = QColor("#f3ecff");
        p.rowBcast = QColor("#ffedd5");
        p.rowDefault = QColor("#fdfdfd");
        p.rowFg = QColor("#111827");
        p.macSrcFg = QColor("#0369a1");
        p.macDstFg = QColor("#111827");
        p.macBcastFg = QColor("#b45309");
        p.etherTypeFg = QColor("#047857");
        p.hexBg = "#fbfcfd";
        p.hexFg = "#111827";
        p.hexOffset = "#64748b";
        p.hexBorder = "#bcc5d0";
        p.hexDstFg = "#b45309";
        p.hexSrcFg = "#0369a1";
        p.hexTypeFg = "#047857";
        p.hexHlBg = "#1b4f72";
        p.hexHlFg = "#ffffff";
        p.hexSep = "#94a3b8";
        p.hexInfoFg = "#4b5563";
        // Status bar is dark navy in CompactNavy!
        p.statusDriverFg = "#38bdf8";
        p.statusRxFg = "#34d399";
        p.statusTxFg = "#fbbf24";
        p.statusLiveFg = "#94a3b8";
        p.statusLiveActiveFg = "#34d399";
        p.statusRateFg = "#f1f5f9";
        p.statusErrFg = "#f87171";
        break;

    case AppTheme::ClassicLight:
    default:
        p.isDark = false;
        p.name = "经典 Wireshark 亮白";
        p.key = "classic-light";
        p.labelAccent = "#1679a7";
        p.labelDst = "#b45309";
        p.labelSrc = "#1679a7";
        p.labelType = "#15803d";
        p.labelPayload = "#6d28d9";
        p.labelMuted = "#57606a";
        p.datBannerBg = "#e8f4fa";
        p.datBannerBorder = "#1679a7";
        p.datBannerFg = "#0e5578";
        p.rowFpga = QColor("#e4f7e4");
        p.rowIpv4 = QColor("#e7ebff");
        p.rowArp = QColor("#faf0d7");
        p.rowPtp = QColor("#f3e8ff");
        p.rowBcast = QColor("#fff1e0");
        p.rowDefault = QColor("#ffffff");
        p.rowFg = QColor("#1f2328");
        p.macSrcFg = QColor("#0d5c86");
        p.macDstFg = QColor("#1f2328");
        p.macBcastFg = QColor("#b45309");
        p.etherTypeFg = QColor("#157347");
        p.hexBg = "#ffffff";
        p.hexFg = "#1f2328";
        p.hexOffset = "#6e7781";
        p.hexBorder = "#c8cdd4";
        p.hexDstFg = "#b45309";
        p.hexSrcFg = "#0d5c86";
        p.hexTypeFg = "#157347";
        p.hexHlBg = "#0078d7";
        p.hexHlFg = "#ffffff";
        p.hexSep = "#aeb6bf";
        p.hexInfoFg = "#57606a";
        p.statusDriverFg = "#15803d";
        p.statusRxFg = "#157347";
        p.statusTxFg = "#b45309";
        p.statusLiveFg = "#57606a";
        p.statusLiveActiveFg = "#15803d";
        p.statusRateFg = "#1f2328";
        p.statusErrFg = "#dc2626";
        break;
    }
    return p;
}

inline QString getThemeStyleSheet(AppTheme theme)
{
    QString bg, surface, surfaceAlt, menuBg, menuFg, topBarBg, topBarFg;
    QString border, borderSubtle, fg, fgMuted;
    QString accent, accentHover, selectBg, selectFg;
    QString inputBg, btnBg, btnHover, btnFg;
    QString headerBg, headerFg, statusBg, statusFg;
    QString scrollBg, scrollHandle, scrollHover;
    QString filterBg, filterBorder;
    QString radius = "3px";

    switch (theme) {
    case AppTheme::WiresharkDark:
        bg = "#1e1f22"; surface = "#232529"; surfaceAlt = "#282a2f";
        menuBg = "#1b1c1f"; menuFg = "#dce0e6";
        topBarBg = "#25272b"; topBarFg = "#dce0e6";
        border = "#393c43"; borderSubtle = "#2f3238";
        fg = "#dce0e6"; fgMuted = "#8f96a3";
        accent = "#2d8fd5"; accentHover = "#3ea0e6";
        selectBg = "#1e5b8c"; selectFg = "#ffffff";
        inputBg = "#191a1d"; btnBg = "#2e3137"; btnHover = "#3a3e46"; btnFg = "#e2e6ec";
        headerBg = "#2b2d32"; headerFg = "#b8bec8";
        statusBg = "#1b1c1f"; statusFg = "#a9b1bd";
        scrollBg = "#1a1b1e"; scrollHandle = "#3f434c"; scrollHover = "#525763";
        filterBg = "#1e2d24"; filterBorder = "#38704c";
        radius = "4px";
        break;

    case AppTheme::AzureIndustrial:
        bg = "#e6edf5"; surface = "#ffffff"; surfaceAlt = "#f4f7fb";
        menuBg = "#dce6f2"; menuFg = "#182738";
        topBarBg = "#edf2f8"; topBarFg = "#182738";
        border = "#b8c9dc"; borderSubtle = "#d6e1ee";
        fg = "#182738"; fgMuted = "#526880";
        accent = "#1d5fa7"; accentHover = "#174d89";
        selectBg = "#1d5fa7"; selectFg = "#ffffff";
        inputBg = "#ffffff"; btnBg = "#f6f9fd"; btnHover = "#dfeaf7"; btnFg = "#1c324a";
        headerBg = "#e3ebf5"; headerFg = "#1e3a5f";
        statusBg = "#dce6f2"; statusFg = "#223b56";
        scrollBg = "#e8eff7"; scrollHandle = "#b0c4da"; scrollHover = "#8fa9c7";
        filterBg = "#eef6ff"; filterBorder = "#6ba3dc";
        radius = "5px";
        break;

    case AppTheme::CompactNavy:
        bg = "#eaedf0"; surface = "#fdfdfd"; surfaceAlt = "#f3f5f7";
        menuBg = "#1b2838"; menuFg = "#e2e8f0";
        topBarBg = "#243447"; topBarFg = "#f1f5f9";
        border = "#bcc5d0"; borderSubtle = "#d8dee6";
        fg = "#111827"; fgMuted = "#4b5563";
        accent = "#0284c7"; accentHover = "#0369a1";
        selectBg = "#1b4f72"; selectFg = "#ffffff";
        inputBg = "#ffffff"; btnBg = "#f3f5f7"; btnHover = "#e2e8f0"; btnFg = "#111827";
        headerBg = "#dfe4ea"; headerFg = "#1e293b";
        statusBg = "#1b2838"; statusFg = "#cbd5e1";
        scrollBg = "#e2e8f0"; scrollHandle = "#94a3b8"; scrollHover = "#64748b";
        filterBg = "#f0f9ff"; filterBorder = "#38bdf8";
        radius = "2px";
        break;

    case AppTheme::ClassicLight:
    default:
        bg = "#f0f0f0"; surface = "#ffffff"; surfaceAlt = "#f7f8fa";
        menuBg = "#f5f6f7"; menuFg = "#1f2328";
        topBarBg = "#eceef1"; topBarFg = "#1f2328";
        border = "#c8cdd4"; borderSubtle = "#dde1e6";
        fg = "#1f2328"; fgMuted = "#57606a";
        accent = "#1679a7"; accentHover = "#12648b";
        selectBg = "#0078d7"; selectFg = "#ffffff";
        inputBg = "#ffffff"; btnBg = "#f6f8fa"; btnHover = "#e6ebf1"; btnFg = "#24292f";
        headerBg = "#eef0f3"; headerFg = "#333333";
        statusBg = "#eceef1"; statusFg = "#333333";
        scrollBg = "#eceef1"; scrollHandle = "#c0c6ce"; scrollHover = "#9aa2ac";
        filterBg = "#e8f5e9"; filterBorder = "#81c784";
        radius = "3px";
        break;
    }

    QString topBarExtra;
    if (theme == AppTheme::CompactNavy) {
        topBarExtra = QString(R"(
            QWidget#topBarWidget QLabel, QWidget#topBarWidget QCheckBox {
                color: #e2e8f0;
                background: transparent;
            }
            QWidget#topBarWidget QPushButton {
                background-color: #32465e;
                color: #f1f5f9;
                border: 1px solid #47607d;
            }
            QWidget#topBarWidget QPushButton:hover {
                background-color: #3f5774;
                border-color: #38bdf8;
            }
            QWidget#topBarWidget QLineEdit, QWidget#topBarWidget QComboBox {
                background-color: #16222f;
                color: #f1f5f9;
                border: 1px solid #3f5774;
            }
        )");
    }

    QString qss = QString(R"(
        QWidget {
            background-color: %1;
            color: %2;
            font-family: "Segoe UI", "Microsoft YaHei UI", sans-serif;
            font-size: 12px;
        }
        QMainWindow {
            background-color: %1;
        }

        /* Wireshark-style Menu Bar */
        QMenuBar {
            background-color: %3;
            color: %4;
            border-bottom: 1px solid %5;
            padding: 2px 4px;
            spacing: 2px;
        }
        QMenuBar::item {
            background: transparent;
            padding: 4px 10px;
            border-radius: %18;
        }
        QMenuBar::item:selected {
            background-color: %8;
            color: #ffffff;
        }
        QMenu {
            background-color: %19;
            color: %2;
            border: 1px solid %5;
            padding: 4px;
        }
        QMenu::item {
            padding: 5px 26px 5px 12px;
            border-radius: %18;
        }
        QMenu::item:selected {
            background-color: %8;
            color: #ffffff;
        }
        QMenu::separator {
            height: 1px;
            background: %6;
            margin: 4px 6px;
        }

        /* Top Toolbar */
        QWidget#topBarWidget {
            background-color: %7;
            border: 1px solid %5;
            border-radius: %18;
        }
        QWidget#topBarLeftWidget, QWidget#topBarRightWidget {
            background: transparent;
            border: none;
        }

        /* GroupBox (titleless clean Wireshark pane frame) */
        QGroupBox {
            border: 1px solid %5;
            border-radius: %18;
            margin-top: 0px;
            padding-top: 0px;
            background-color: %19;
        }

        /* TabWidget (for Layout Switch & Help Dialog) */
        QTabWidget::pane {
            border: 1px solid %5;
            background-color: %19;
            border-radius: %18;
            top: -1px;
        }
        QTabBar::tab {
            background-color: %20;
            color: %15;
            border: 1px solid %5;
            border-bottom: none;
            padding: 6px 22px;
            min-width: 84px;
            margin-right: 2px;
            border-top-left-radius: %18;
            border-top-right-radius: %18;
        }
        QTabBar::tab:selected {
            background-color: %19;
            color: %8;
            border-bottom: 2px solid %8;
        }
        QTabBar::tab:hover:!selected {
            background-color: %13;
        }

        /* Buttons */
        QPushButton {
            background-color: %12;
            color: %14;
            border: 1px solid %5;
            border-radius: %18;
            padding: 4px 10px;
            font-weight: 500;
            min-height: 20px;
        }
        QPushButton:hover {
            background-color: %13;
            border-color: %8;
        }
        QPushButton:pressed {
            background-color: %8;
            color: #ffffff;
        }
        QPushButton:disabled {
            opacity: 0.5;
            color: %15;
        }

        QPushButton#btnStart {
            background-color: %8;
            border: 1px solid %8;
            color: #ffffff;
            font-weight: bold;
            padding: 4px 12px;
        }
        QPushButton#btnStart:hover {
            background-color: %9;
            border-color: %9;
        }

        QPushButton#btnStop {
            background-color: #dc2626;
            border: 1px solid #b91c1c;
            color: #ffffff;
            font-weight: bold;
            padding: 4px 12px;
        }
        QPushButton#btnStop:hover {
            background-color: #ef4444;
        }

        QPushButton#btnSend {
            background-color: %8;
            border: 1px solid %8;
            color: #ffffff;
            font-weight: bold;
            font-size: 12px;
            padding: 5px 14px;
        }
        QPushButton#btnSend:hover {
            background-color: %9;
        }

        QPushButton#btnSavePcap {
            background-color: %12;
            border: 1px solid %8;
            color: %8;
            font-weight: 600;
        }
        QPushButton#btnSavePcap:hover {
            background-color: %8;
            color: #ffffff;
        }

        /* Inputs & Combos */
        QLineEdit, QTextEdit, QPlainTextEdit, QSpinBox, QComboBox {
            background-color: %11;
            color: %2;
            border: 1px solid %5;
            border-radius: %18;
            padding: 3px 7px;
            selection-background-color: %10;
            selection-color: %21;
        }
        QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus, QSpinBox:focus, QComboBox:focus {
            border: 1px solid %8;
        }
        QLineEdit#filterInput {
            background-color: %25;
            border: 1px solid %26;
        }
        QComboBox::drop-down {
            subcontrol-origin: padding;
            subcontrol-position: top right;
            width: 22px;
            border-left: 1px solid %6;
            background: transparent;
        }
        QComboBox::down-arrow {
            width: 0px;
            height: 0px;
            border-left: 4px solid transparent;
            border-right: 4px solid transparent;
            border-top: 5px solid %15;
        }
        QComboBox QAbstractItemView {
            background-color: %19;
            color: %2;
            selection-background-color: %10;
            selection-color: %21;
            border: 1px solid %5;
            outline: 0px;
            padding: 2px;
        }
        QComboBox QAbstractItemView::item {
            min-height: 26px;
            padding: 4px 8px;
        }
        QComboBox QAbstractItemView::item:hover {
            background-color: %13;
            color: %14;
        }
        QComboBox QAbstractItemView::item:selected {
            background-color: %10;
            color: %21;
        }

        /* Packet Table (Wireshark style) */
        QTableWidget {
            background-color: %19;
            alternate-background-color: %20;
            color: %2;
            gridline-color: %6;
            border: 1px solid %5;
            border-radius: %18;
            selection-background-color: %10;
            selection-color: %21;
        }
        QTableWidget::item {
            padding: 2px 6px;
        }
        QTableWidget::item:selected {
            background-color: %10;
            color: %21;
        }
        QHeaderView::section {
            background-color: %16;
            color: %17;
            padding: 4px 5px;
            border: none;
            border-right: 1px solid %6;
            border-bottom: 1px solid %5;
            font-weight: 600;
            font-size: 11px;
        }

        /* Protocol Tree */
        QTreeWidget {
            background-color: %19;
            color: %2;
            border: 1px solid %5;
            border-radius: %18;
            selection-background-color: %10;
            selection-color: %21;
            padding: 2px;
        }
        QTreeWidget::item {
            padding: 2px 4px;
        }
        QTreeWidget::item:selected {
            background-color: %10;
            color: %21;
        }

        /* Scrollbars */
        QScrollBar:vertical {
            background: %22;
            width: 8px;
            margin: 0px;
        }
        QScrollBar::handle:vertical {
            background: %23;
            min-height: 24px;
            border-radius: 4px;
        }
        QScrollBar::handle:vertical:hover {
            background: %24;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
        QScrollBar:horizontal {
            background: %22;
            height: 8px;
            margin: 0px;
        }
        QScrollBar::handle:horizontal {
            background: %23;
            min-width: 24px;
            border-radius: 4px;
        }
        QScrollBar::handle:horizontal:hover {
            background: %24;
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            width: 0px;
        }

        /* Splitter */
        QSplitter::handle {
            background-color: %6;
        }
        QSplitter::handle:horizontal {
            width: 3px;
        }
        QSplitter::handle:vertical {
            height: 3px;
        }

        /* Status Bar */
        QStatusBar {
            background-color: %27;
            color: %28;
            border-top: 1px solid %5;
            font-size: 11px;
        }
        QStatusBar QLabel {
            background: transparent;
        }

        /* CheckBox & RadioButton */
        QCheckBox, QRadioButton {
            background: transparent;
            color: %2;
            spacing: 5px;
        }
        QLabel {
            background: transparent;
        }
        QDialog {
            background-color: %19;
            color: %2;
        }
    )")
    .arg(bg)            // %1
    .arg(fg)            // %2
    .arg(menuBg)        // %3
    .arg(menuFg)        // %4
    .arg(border)        // %5
    .arg(borderSubtle)  // %6
    .arg(topBarBg)      // %7
    .arg(accent)        // %8
    .arg(accentHover)   // %9
    .arg(selectBg)      // %10
    .arg(inputBg)       // %11
    .arg(btnBg)         // %12
    .arg(btnHover)      // %13
    .arg(btnFg)         // %14
    .arg(fgMuted)       // %15
    .arg(headerBg)      // %16
    .arg(headerFg)      // %17
    .arg(radius)        // %18
    .arg(surface)       // %19
    .arg(surfaceAlt)    // %20
    .arg(selectFg)      // %21
    .arg(scrollBg)      // %22
    .arg(scrollHandle)  // %23
    .arg(scrollHover)   // %24
    .arg(filterBg)      // %25
    .arg(filterBorder)  // %26
    .arg(statusBg)      // %27
    .arg(statusFg);     // %28

    return qss + topBarExtra;
}

#endif // THEME_MANAGER_H
