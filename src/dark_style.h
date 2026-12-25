// Copyright (C) 2026 mhlicq <mhlicq@163.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef DARK_STYLE_H
#define DARK_STYLE_H

#include <QString>

inline QString getDarkStyleSheet()
{
    return R"(
        /* Global Window & Fonts */
        QWidget {
            background-color: #12141a;
            color: #e2e8f0;
            font-family: "Segoe UI", "Microsoft YaHei UI", -apple-system, sans-serif;
            font-size: 12px;
        }

        /* Top Toolbar & Panels */
        QWidget#topBarWidget {
            background: #171a23;
            border: 1px solid #1e2330;
            border-radius: 8px;
        }
        QWidget#topBarLeftWidget, QWidget#topBarRightWidget {
            background: transparent;
            border: none;
        }

        /* GroupBox Card Styling */
        QGroupBox {
            font-size: 11px;
            font-weight: 600;
            border: 1px solid #1e2330;
            border-radius: 6px;
            margin-top: 6px;
            padding-top: 6px;
            background-color: #151821;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            left: 10px;
            top: 0px;
            padding: 0 4px;
            color: #64748b;
            font-size: 11px;
            font-weight: 600;
            background: transparent;
        }

        /* Buttons Base */
        QPushButton {
            background-color: #1e2330;
            color: #e2e8f0;
            border: 1px solid #2d3548;
            border-radius: 6px;
            padding: 5px 12px;
            font-weight: 600;
            font-size: 12px;
            min-height: 22px;
        }
        QPushButton:hover {
            background-color: #272e3f;
            border-color: #404b66;
            color: #ffffff;
        }
        QPushButton:pressed {
            background-color: #141720;
        }
        QPushButton:disabled {
            background-color: #13151c;
            color: #475569;
            border-color: #1a1e28;
        }

        /* Action Buttons */
        QPushButton#btnStart {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #10b981, stop:1 #059669);
            border: 1px solid #34d399;
            color: #ffffff;
            font-weight: bold;
            border-radius: 6px;
            padding: 6px 14px;
        }
        QPushButton#btnStart:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #34d399, stop:1 #10b981);
            border-color: #6ee7b7;
        }
        QPushButton#btnStart:pressed {
            background: #047857;
        }

        QPushButton#btnStop {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #ef4444, stop:1 #dc2626);
            border: 1px solid #f87171;
            color: #ffffff;
            font-weight: bold;
            border-radius: 6px;
            padding: 6px 14px;
        }
        QPushButton#btnStop:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #f87171, stop:1 #ef4444);
            border-color: #fca5a5;
        }
        QPushButton#btnStop:pressed {
            background: #b91c1c;
        }

        QPushButton#btnSend {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #3b82f6, stop:1 #2563eb);
            border: 1px solid #60a5fa;
            color: #ffffff;
            font-weight: bold;
            font-size: 13px;
            border-radius: 6px;
            padding: 6px 16px;
        }
        QPushButton#btnSend:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #60a5fa, stop:1 #3b82f6);
            border-color: #93c5fd;
        }
        QPushButton#btnSend:pressed {
            background: #1d4ed8;
        }

        QPushButton#btnSavePcap {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #0284c7, stop:1 #0369a1);
            border: 1px solid #38bdf8;
            color: #ffffff;
            font-weight: bold;
        }
        QPushButton#btnSavePcap:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #38bdf8, stop:1 #0284c7);
        }

        QPushButton#btnSavePayload {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #7c3aed, stop:1 #6d28d9);
            border: 1px solid #a78bfa;
            color: #ffffff;
            font-weight: bold;
        }
        QPushButton#btnSavePayload:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #8b5cf6, stop:1 #7c3aed);
            border-color: #c4b5fd;
        }
        QPushButton#btnSavePayload:pressed {
            background: #5b21b6;
        }

        QPushButton#btnExportCsv {
            background: #1e2330;
            border: 1px solid #2d3548;
            color: #e2e8f0;
        }
        QPushButton#btnExportCsv:hover {
            background: #272e3f;
            border-color: #60a5fa;
        }

        QPushButton#btnActionSecondary {
            background: #1d222e;
            border: 1px solid #2b3345;
            color: #93c5fd;
            font-weight: 500;
        }
        QPushButton#btnActionSecondary:hover {
            background: #252c3c;
            border-color: #60a5fa;
            color: #ffffff;
        }

        /* Inputs & Combos */
        QLineEdit, QTextEdit, QPlainTextEdit, QSpinBox, QComboBox {
            background-color: #0f1117;
            color: #ffffff;
            border: 1px solid #252b3b;
            border-radius: 6px;
            padding: 5px 8px;
            selection-background-color: #3b82f6;
            selection-color: #ffffff;
        }
        QLineEdit:focus, QTextEdit:focus, QPlainTextEdit:focus, QSpinBox:focus, QComboBox:focus {
            border: 1px solid #3b82f6;
            background-color: #12151f;
        }
        QComboBox::drop-down {
            subcontrol-origin: padding;
            subcontrol-position: top right;
            width: 22px;
            border-left: 1px solid #252b3b;
        }
        QComboBox QAbstractItemView {
            background-color: #171b24;
            color: #f3f4f6;
            selection-background-color: #2563eb;
            selection-color: #ffffff;
            border: 1px solid #2d3548;
            border-radius: 4px;
            padding: 4px;
        }

        /* Table Widget */
        QTableWidget {
            background-color: #111319;
            alternate-background-color: #151821;
            color: #e2e8f0;
            gridline-color: #1b1f2b;
            border: 1px solid #1c202b;
            border-radius: 6px;
            selection-background-color: #1e3a5f;
            selection-color: #ffffff;
        }
        QTableWidget::item {
            padding: 4px 6px;
            border: none;
        }
        QTableWidget::item:selected {
            background-color: #1e3a5f;
            color: #ffffff;
        }
        QTableWidget::item:hover {
            background-color: #1c2230;
        }

        /* Table Header */
        QHeaderView::section {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #1a1e29, stop:1 #141720);
            color: #94a3b8;
            padding: 4px 3px;
            border: 1px solid #1c202b;
            border-top: none;
            border-left: none;
            font-weight: bold;
            font-size: 11px;
        }

        /* Tree Widget */
        QTreeWidget {
            background-color: #111319;
            color: #e2e8f0;
            border: 1px solid #1c202b;
            border-radius: 6px;
            selection-background-color: #1e3a5f;
            selection-color: #ffffff;
            padding: 4px;
        }
        QTreeWidget::item {
            padding: 3px;
        }
        QTreeWidget::item:hover {
            background-color: #1c2230;
            border-radius: 4px;
        }
        QTreeWidget::item:selected {
            background-color: #1e3a5f;
            border-radius: 4px;
        }

        /* ScrollBar */
        QScrollBar:vertical {
            background: #0e1015;
            width: 7px;
            margin: 0px;
            border-radius: 3px;
        }
        QScrollBar::handle:vertical {
            background: #283042;
            min-height: 24px;
            border-radius: 3px;
        }
        QScrollBar::handle:vertical:hover {
            background: #3e485e;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
        QScrollBar::horizontal {
            background: #0e1015;
            height: 7px;
            margin: 0px;
            border-radius: 3px;
        }
        QScrollBar::handle:horizontal {
            background: #283042;
            min-width: 24px;
            border-radius: 3px;
        }
        QScrollBar::handle:horizontal:hover {
            background: #3e485e;
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal {
            width: 0px;
        }

        /* Seamless Splitter - Completely invisible border & handle */
        QSplitter::handle {
            background-color: transparent;
            border: none;
            margin: 0px;
            padding: 0px;
        }
        QSplitter::handle:horizontal {
            width: 0px;
            background: transparent;
        }
        QSplitter::handle:vertical {
            height: 0px;
            background: transparent;
        }

        /* StatusBar */
        QStatusBar {
            background-color: #101217;
            color: #9ca3af;
            border-top: 1px solid #1a1e28;
            font-size: 11px;
        }

        /* CheckBox & RadioButton */
        QCheckBox, QRadioButton {
            color: #cbd5e1;
            spacing: 6px;
            font-size: 12px;
        }
        QCheckBox::indicator, QRadioButton::indicator {
            width: 15px;
            height: 15px;
            background-color: #0f1117;
            border: 1px solid #2d3548;
            border-radius: 4px;
        }
        QRadioButton::indicator {
            border-radius: 8px;
        }
        QCheckBox::indicator:hover, QRadioButton::indicator:hover {
            border-color: #60a5fa;
        }
        QCheckBox::indicator:checked, QRadioButton::indicator:checked {
            background-color: #2563eb;
            border-color: #60a5fa;
        }
    )";
}

#endif // DARK_STYLE_H
