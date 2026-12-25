// Copyright (C) 2026 mhlicq <mhlicq@163.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HEX_VIEWER_H
#define HEX_VIEWER_H

#include <QWidget>
#include <QByteArray>
#include <QTextEdit>
#include <QColor>
#include <QLabel>
#include <QScrollBar>
#include "theme_manager.h"

class HexViewer : public QWidget
{
    Q_OBJECT
public:
    explicit HexViewer(QWidget *parent = nullptr);

    // Set raw data to display
    void setData(const QByteArray &data);
    void clear();

    // Set specific byte region to highlight
    void setHighlight(int offset, int length, const QColor &color = QColor(0, 120, 212, 100));
    void clearHighlight();

    // Update colors dynamically when switching themes
    void applyTheme(const ThemePalette &palette);
    void setLanguage(AppLang lang);

signals:
    void byteSelected(int offset, uchar value);

private slots:
    void onCursorPositionChanged();

private:
    void renderView();
    int byteOffsetFromCursor(const QTextCursor &cursor) const;

    QTextEdit *m_textEdit;
    QLabel *m_lblInfo;
    QByteArray m_data;
    int m_highlightStart;
    int m_highlightLength;
    QColor m_highlightColor;
    bool m_isInternalRendering;
    ThemePalette m_palette;
};

#endif // HEX_VIEWER_H
