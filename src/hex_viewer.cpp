// Copyright (C) 2026 mhlicq <mhlicq@163.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "hex_viewer.h"
#include <QVBoxLayout>
#include <QFontDatabase>
#include <QFont>
#include <QTextCursor>
#include <QTextBlock>

HexViewer::HexViewer(QWidget *parent)
    : QWidget(parent)
    , m_highlightStart(-1)
    , m_highlightLength(0)
    , m_highlightColor(0, 120, 212, 120)
    , m_isInternalRendering(false)
    , m_palette(getThemePalette(AppTheme::ClassicLight))
{
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);

    m_textEdit = new QTextEdit(this);
    m_textEdit->setReadOnly(true);
    m_textEdit->setLineWrapMode(QTextEdit::NoWrap);

    // Monospace font
    QFont font("Consolas", 10);
    if (!font.exactMatch()) {
        font = QFont("Courier New", 10);
    }
    font.setStyleHint(QFont::Monospace);
    m_textEdit->setFont(font);

    m_lblInfo = new QLabel("💡 提示: 点击右侧任意 ASCII 字符或左侧 HEX 字节，即可双向联动定位", this);
    applyTheme(m_palette);

    layout->addWidget(m_textEdit, 1);
    layout->addWidget(m_lblInfo);

    connect(m_textEdit, &QTextEdit::cursorPositionChanged, this, &HexViewer::onCursorPositionChanged);
}

void HexViewer::setData(const QByteArray &data)
{
    m_data = data;
    m_highlightStart = -1;
    m_highlightLength = 0;
    renderView();
}

void HexViewer::clear()
{
    m_data.clear();
    m_highlightStart = -1;
    m_highlightLength = 0;
    m_isInternalRendering = true;
    m_textEdit->clear();
    m_lblInfo->setText("💡 提示: 点击右侧任意 ASCII 字符或左侧 HEX 字节，即可双向联动定位");
    m_isInternalRendering = false;
}

void HexViewer::setHighlight(int offset, int length, const QColor &color)
{
    m_highlightStart = offset;
    m_highlightLength = length;
    m_highlightColor = color;
    renderView();
}

void HexViewer::clearHighlight()
{
    m_highlightStart = -1;
    m_highlightLength = 0;
    renderView();
}

void HexViewer::applyTheme(const ThemePalette &palette)
{
    m_palette = palette;
    if (m_textEdit) {
        m_textEdit->setStyleSheet(QString(
            "QTextEdit {"
            "   background-color: %1;"
            "   color: %2;"
            "   border: 1px solid %3;"
            "   border-radius: 3px;"
            "   selection-background-color: %4;"
            "   selection-color: %5;"
            "   font-family: 'Consolas', 'Courier New', monospace;"
            "   font-size: 13px;"
            "}"
        ).arg(m_palette.hexBg, m_palette.hexFg, m_palette.hexBorder, m_palette.hexHlBg, m_palette.hexHlFg));
    }
    if (m_lblInfo) {
        m_lblInfo->setStyleSheet(QString("color: %1; font-size: 11px; padding: 2px 4px;").arg(m_palette.hexInfoFg));
    }
    renderView();
}

void HexViewer::setLanguage(AppLang lang)
{
    if (m_lblInfo && m_highlightStart < 0) {
        m_lblInfo->setText(lang == AppLang::EnUS
                               ? "💡 Tip: Click any HEX byte or ASCII character to highlight & locate"
                               : "💡 提示: 点击右侧任意 ASCII 字符或左侧 HEX 字节，即可双向联动定位");
    }
}

int HexViewer::byteOffsetFromCursor(const QTextCursor &cursor) const
{
    if (m_data.isEmpty()) return -1;

    int blockNum = cursor.blockNumber();
    int col = cursor.positionInBlock();

    int rowStartByte = blockNum * 16;
    if (rowStartByte >= m_data.size()) return -1;

    int byteCol = -1;

    // Line format:
    // Offset (10 chars): "00000000  " (indices 0..9)
    // Hex 0..7 (24 chars): "9C 7B EF 4F 88 75 6C 1F " (indices 10..33)
    // Space (1 char): " " (index 34)
    // Hex 8..15 (24 chars): "F7 06 8A BD 08 00 45 00 " (indices 35..58)
    // Separator (4 chars): "  | " (indices 59..62)
    // ASCII 0..15 (16 chars): ".{.O.ul.......E." (indices 63..78)
    // End (2 chars): " |" (indices 79..80)

    if (col >= 10 && col < 34) {
        byteCol = (col - 10) / 3;
    } else if (col >= 35 && col < 59) {
        byteCol = 8 + (col - 35) / 3;
    } else if (col >= 63 && col <= 78) {
        byteCol = col - 63;
    }

    if (byteCol >= 0 && byteCol < 16) {
        int targetByte = rowStartByte + byteCol;
        if (targetByte < m_data.size()) {
            return targetByte;
        }
    }
    return -1;
}

void HexViewer::onCursorPositionChanged()
{
    if (m_isInternalRendering || m_data.isEmpty()) return;

    QTextCursor cursor = m_textEdit->textCursor();

    if (cursor.hasSelection()) {
        int startPos = cursor.selectionStart();
        int endPos = cursor.selectionEnd();

        QTextCursor startCursor = cursor;
        startCursor.setPosition(startPos);
        QTextCursor endCursor = cursor;
        endCursor.setPosition(endPos > 0 ? endPos - 1 : 0);

        int startByte = byteOffsetFromCursor(startCursor);
        int endByte = byteOffsetFromCursor(endCursor);

        if (startByte >= 0 && endByte >= 0 && startByte <= endByte) {
            m_highlightStart = startByte;
            m_highlightLength = endByte - startByte + 1;
            renderView();
            return;
        }
    }

    int byteIdx = byteOffsetFromCursor(cursor);
    if (byteIdx >= 0 && byteIdx < m_data.size()) {
        m_highlightStart = byteIdx;
        m_highlightLength = 1;
        uchar val = static_cast<uchar>(m_data.at(byteIdx));
        QChar asciiChar = (val >= 32 && val <= 126) ? QChar(val) : QChar('.');
        if (m_lblInfo) {
            m_lblInfo->setText(QString("选中字节 -> 偏移: 0x%1 (%2) | HEX: 0x%3 | DEC: %4 | ASCII: '%5'")
                               .arg(byteIdx, 4, 16, QChar('0')).toUpper()
                               .arg(byteIdx)
                               .arg(val, 2, 16, QChar('0')).toUpper()
                               .arg(val)
                               .arg(asciiChar));
        }
        emit byteSelected(byteIdx, val);
        renderView();
    }
}

void HexViewer::renderView()
{
    if (m_data.isEmpty()) {
        m_isInternalRendering = true;
        m_textEdit->setHtml(QString("<span style='color: %1; font-style: italic;'>[ 无数据 / No Data ]</span>").arg(m_palette.hexOffset));
        m_isInternalRendering = false;
        if (m_lblInfo) m_lblInfo->setText("💡 提示: 点击右侧任意 ASCII 字符或左侧 HEX 字节，即可双向联动定位");
        return;
    }

    int scrollPos = m_textEdit->verticalScrollBar()->value();
    QTextCursor oldCursor = m_textEdit->textCursor();
    int oldPos = oldCursor.position();

    const uchar *bytes = reinterpret_cast<const uchar*>(m_data.constData());
    int totalBytes = m_data.size();

    QString html;
    html.reserve(totalBytes * 35);
    html += "<pre style='margin:0; padding:4px; font-family:Consolas, Courier New, monospace; line-height:140%;'>";

    for (int row = 0; row < totalBytes; row += 16) {
        // Offset column (e.g. 00000000:)
        html += QString("<span style='color:%1;'>%2  </span>")
                    .arg(m_palette.hexOffset)
                    .arg(row, 8, 16, QLatin1Char('0')).toUpper();

        // 16 Hex bytes column
        QString hexPart;
        QString asciiPart;

        for (int col = 0; col < 16; ++col) {
            int byteIndex = row + col;
            if (col == 8) {
                hexPart += " ";
            }

            if (byteIndex < totalBytes) {
                uchar b = bytes[byteIndex];
                QString hexByte = QString("%1").arg(b, 2, 16, QLatin1Char('0')).toUpper();

                // Check highlight
                bool isHighlighted = false;
                if (m_highlightStart >= 0 && byteIndex >= m_highlightStart && byteIndex < (m_highlightStart + m_highlightLength)) {
                    isHighlighted = true;
                }

                // Check preset protocol segments if no active selection
                QString bgColor;
                QString fgColor = m_palette.hexFg;

                if (isHighlighted) {
                    bgColor = m_palette.hexHlBg;
                    fgColor = m_palette.hexHlFg;
                } else if (byteIndex < 6) {
                    fgColor = m_palette.hexDstFg;
                } else if (byteIndex < 12) {
                    fgColor = m_palette.hexSrcFg;
                } else if (byteIndex < 14) {
                    fgColor = m_palette.hexTypeFg;
                } else {
                    fgColor = m_palette.hexFg;
                }

                if (!bgColor.isEmpty()) {
                    hexPart += QString("<span style='background-color:%1; color:%2; font-weight:bold;'>%3</span> ")
                                   .arg(bgColor, fgColor, hexByte);
                } else {
                    hexPart += QString("<span style='color:%1;'>%2</span> ")
                                   .arg(fgColor, hexByte);
                }

                // ASCII char
                QChar asciiChar = (b >= 32 && b <= 126) ? QChar(b) : QChar('.');
                QString safeChar = (asciiChar == '<') ? "&lt;" : (asciiChar == '>') ? "&gt;" : (asciiChar == '&') ? "&amp;" : QString(asciiChar);

                if (isHighlighted) {
                    asciiPart += QString("<span style='background-color:%1; color:%2; font-weight:bold;'>%3</span>")
                                     .arg(bgColor, fgColor, safeChar);
                } else {
                    asciiPart += QString("<span style='color:%1;'>%2</span>")
                                     .arg(fgColor, safeChar);
                }
            } else {
                hexPart += "   ";
                asciiPart += " ";
            }
        }

        html += hexPart;
        html += QString("  <span style='color:%1;'>|</span> ").arg(m_palette.hexSep);
        html += asciiPart;
        html += QString(" <span style='color:%1;'>|</span>\n").arg(m_palette.hexSep);
    }

    html += "</pre>";

    m_isInternalRendering = true;
    m_textEdit->setHtml(html);
    QTextCursor newCursor = m_textEdit->textCursor();
    if (oldPos <= m_textEdit->toPlainText().length()) {
        newCursor.setPosition(oldPos);
        m_textEdit->setTextCursor(newCursor);
    }
    m_textEdit->verticalScrollBar()->setValue(scrollPos);
    m_isInternalRendering = false;
}
