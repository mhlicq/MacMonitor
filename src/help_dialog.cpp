// Copyright (C) 2026 mhlicq <mhlicq@163.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "help_dialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QFrame>
#include <QLabel>
#include <QClipboard>
#include <QApplication>
#include <QDesktopServices>
#include <QUrl>
#include <QMessageBox>
#include <QSysInfo>
#include <QDir>
#include <QFileInfo>
#include <QPainter>

static const char *kAuthorEmail = "mhlicq@163.com";

HelpDialog::HelpDialog(const ThemePalette &palette, const QString &driverSummary, AppLang lang, QWidget *parent)
    : QDialog(parent)
    , m_palette(palette)
    , m_driverSummary(driverSummary)
    , m_lang(lang)
    , m_tabs(nullptr)
{
#ifdef PERSONAL_EDITION
    setWindowTitle(trUi("关于 · MAC层数据收发系统", "About · MacMonitor"));
    setMinimumSize(460, 260);
    resize(480, 270);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(10);
    mainLayout->addWidget(createAboutTab(), 1);
#else
    setWindowTitle(trUi("帮助与关于 · MAC层数据收发系统", "Help & About · MacMonitor"));
    setMinimumSize(560, 440);
    resize(580, 460);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(12, 12, 12, 12);
    mainLayout->setSpacing(10);

    m_tabs = new QTabWidget(this);
    m_tabs->addTab(createContactTab(), trUi("👤 作者联系方式", "👤 Contact"));
    m_tabs->addTab(createDonateTab(), trUi("☕ 赞赏支持", "☕ Support"));
    m_tabs->addTab(createAboutTab(), trUi("ℹ️ 关于", "ℹ️ About"));

    mainLayout->addWidget(m_tabs, 1);
#endif

    QHBoxLayout *footerLayout = new QHBoxLayout();
    QLabel *lblVer = new QLabel(QString("%1 v%2").arg(trUi("版本:", "Version:"), QApplication::applicationVersion()), this);
    lblVer->setStyleSheet(QString("color: %1; font-size: 11px;").arg(m_palette.labelMuted));
    QPushButton *btnClose = new QPushButton(trUi("关闭", "Close"), this);
    btnClose->setMinimumWidth(84);
    connect(btnClose, &QPushButton::clicked, this, &QDialog::accept);

    footerLayout->addWidget(lblVer);
    footerLayout->addStretch();
    footerLayout->addWidget(btnClose);
    mainLayout->addLayout(footerLayout);
}

void HelpDialog::selectTab(int index)
{
    if (m_tabs && index >= 0 && index < m_tabs->count()) {
        m_tabs->setCurrentIndex(index);
    }
}

QWidget *HelpDialog::createContactTab()
{
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    // Feedback hint banner + Copy Version button
    QFrame *hintCard = new QFrame(page);
    hintCard->setFrameShape(QFrame::StyledPanel);
    hintCard->setStyleSheet(QString("QFrame { background-color: %1; border: 1px solid %2; border-radius: 6px; }")
                                .arg(m_palette.datBannerBg, m_palette.datBannerBorder));
    QHBoxLayout *hintLayout = new QHBoxLayout(hintCard);
    hintLayout->setContentsMargins(12, 10, 12, 10);
    hintLayout->setSpacing(10);

    QVBoxLayout *hintTextLayout = new QVBoxLayout();
    hintTextLayout->setSpacing(3);
    QLabel *lblFeedbackTip = new QLabel(trUi("💬 如果使用中有任何问题，请联系作者", "💬 For any issues or feedback, please contact the author"), hintCard);
    lblFeedbackTip->setWordWrap(true);
    lblFeedbackTip->setStyleSheet(QString("font-size: 13px; font-weight: 700; color: %1; border: none; background: transparent;")
                                      .arg(m_palette.datBannerFg));
    QLabel *lblVerInfo = new QLabel(trUi(
                                        QString("当前版本号：v%1（反馈问题时可复制版本号一并提供）").arg(QApplication::applicationVersion()),
                                        QString("Current version: v%1 (copy version info when reporting issues)").arg(QApplication::applicationVersion())),
                                    hintCard);
    lblVerInfo->setWordWrap(true);
    lblVerInfo->setStyleSheet(QString("font-size: 11px; color: %1; border: none; background: transparent;")
                                  .arg(m_palette.labelMuted));
    hintTextLayout->addWidget(lblFeedbackTip);
    hintTextLayout->addWidget(lblVerInfo);

    QPushButton *btnCopyVer = new QPushButton(trUi("📋 复制版本号", "📋 Copy Version"), hintCard);
    btnCopyVer->setMinimumWidth(120);
    connect(btnCopyVer, &QPushButton::clicked, this, [this]() {
        QString verText = QString("MacMonitor v%1 (Qt %2, %3)")
                              .arg(QApplication::applicationVersion(), QT_VERSION_STR, QSysInfo::prettyProductName());
        if (!m_driverSummary.isEmpty()) {
            verText += QString(" | %1").arg(m_driverSummary);
        }
        QApplication::clipboard()->setText(verText);
        QMessageBox::information(this, trUi("已复制版本号", "Version Copied"),
                                 QString("%1\n%2").arg(trUi("已复制到剪贴板：", "Copied to clipboard:"), verText));
    });

    hintLayout->addLayout(hintTextLayout, 1);
    hintLayout->addWidget(btnCopyVer);
    layout->addWidget(hintCard);

    // Author email card
    QFrame *emailRow = new QFrame(page);
    emailRow->setFrameShape(QFrame::StyledPanel);
    QHBoxLayout *hl = new QHBoxLayout(emailRow);
    hl->setContentsMargins(12, 10, 12, 10);
    hl->setSpacing(8);

    QVBoxLayout *vl = new QVBoxLayout();
    vl->setSpacing(3);
    QLabel *lTitle = new QLabel(trUi("📧 作者邮箱", "📧 Author Email"), emailRow);
    lTitle->setStyleSheet("font-weight: 600;");
    QLabel *lVal = new QLabel(kAuthorEmail, emailRow);
    lVal->setTextInteractionFlags(Qt::TextSelectableByMouse);
    lVal->setStyleSheet(QString("color: %1; font-family: Consolas, monospace; font-size: 13px;").arg(m_palette.labelAccent));
    vl->addWidget(lTitle);
    vl->addWidget(lVal);

    QPushButton *btnCopyEmail = new QPushButton(trUi("复制邮箱", "Copy Email"), emailRow);
    btnCopyEmail->setMinimumWidth(96);
    connect(btnCopyEmail, &QPushButton::clicked, this, [this]() {
        QApplication::clipboard()->setText(kAuthorEmail);
        QMessageBox::information(this, trUi("已复制", "Copied"),
                                 QString("%1\n%2").arg(trUi("作者邮箱已复制到剪贴板：", "Author email copied:"), kAuthorEmail));
    });

    QPushButton *btnSendMail = new QPushButton(trUi("发送邮件", "Send Email"), emailRow);
    btnSendMail->setObjectName("btnSend");
    btnSendMail->setMinimumWidth(96);
    connect(btnSendMail, &QPushButton::clicked, this, [this]() {
        QUrl url(QString("mailto:%1?subject=MacMonitor v%2 Feedback")
                     .arg(kAuthorEmail, QApplication::applicationVersion()));
        if (!QDesktopServices::openUrl(url)) {
            QApplication::clipboard()->setText(kAuthorEmail);
            QMessageBox::information(this, trUi("提示", "Notice"),
                                     QString("%1 %2").arg(trUi("未能自动打开邮件客户端，已为您复制邮箱：", "Could not open email client; copied email:"), kAuthorEmail));
        }
    });

    hl->addLayout(vl, 1);
    hl->addWidget(btnCopyEmail);
    hl->addWidget(btnSendMail);
    layout->addWidget(emailRow);

    layout->addStretch();
    return page;
}

QWidget *HelpDialog::createDonateTab()
{
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(14, 14, 14, 14);
    layout->setSpacing(10);

    QLabel *lblMsg = new QLabel(
        trUi("如果这款工具在你的联调或网络协议分析中帮到了您，\n"
             "欢迎扫码请作者喝杯咖啡 ☕，您的支持是持续维护与更新的最大动力！",
             "If this tool helped your debugging or network analysis,\n"
             "consider buying the author a coffee ☕ to support ongoing open-source maintenance!"), page);
    lblMsg->setAlignment(Qt::AlignCenter);
    lblMsg->setWordWrap(true);
    lblMsg->setStyleSheet(QString("color: %1;").arg(m_palette.labelMuted));
    layout->addWidget(lblMsg);

    QFrame *card = new QFrame(page);
    card->setFrameShape(QFrame::StyledPanel);
    QVBoxLayout *vl = new QVBoxLayout(card);
    vl->setContentsMargins(18, 14, 18, 14);
    vl->setSpacing(10);
    vl->setAlignment(Qt::AlignCenter);

    QLabel *qrLbl = new QLabel(card);
    qrLbl->setAlignment(Qt::AlignCenter);
    qrLbl->setFixedSize(224, 224);
    qrLbl->setStyleSheet("background-color: #ffffff; border: 1px solid #d0d7de; border-radius: 8px; padding: 6px;");
    qrLbl->setPixmap(loadOrBuildQrPixmap("qr_wechat.png", QColor("#07c160"), trUi("微信扫一扫", "Scan with WeChat")));

    QLabel *cap = new QLabel(trUi("打开微信扫一扫，支持作者持续开源维护", "Scan with WeChat to support ongoing development"), card);
    cap->setAlignment(Qt::AlignCenter);
    cap->setStyleSheet(QString("color: %1; font-size: 11px;").arg(m_palette.labelMuted));

    vl->addWidget(qrLbl, 0, Qt::AlignCenter);
    vl->addWidget(cap, 0, Qt::AlignCenter);

    layout->addWidget(card, 1, Qt::AlignCenter);

    return page;
}

QWidget *HelpDialog::createAboutTab()
{
    QWidget *page = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(18, 18, 18, 18);
    layout->setSpacing(12);

    QLabel *lblName = new QLabel(trUi("MAC层数据收发系统", "MacMonitor"), page);
    lblName->setStyleSheet(QString("font-size: 18px; font-weight: 700; color: %1;").arg(m_palette.labelAccent));

    QLabel *lblDesc = new QLabel(trUi("简易的wireshark网络分析工具，实现在MAC层进行数据收发（无需协议层）",
                                      "A lightweight Wireshark-style network analyzer for direct MAC-layer packet capture and transmission (protocol-free L2 support)."), page);
    lblDesc->setWordWrap(true);
    lblDesc->setStyleSheet("font-size: 13px; line-height: 160%;");

    QFrame *metaCard = new QFrame(page);
    metaCard->setFrameShape(QFrame::StyledPanel);
    QVBoxLayout *metaLayout = new QVBoxLayout(metaCard);
    metaLayout->setContentsMargins(12, 10, 12, 10);
    metaLayout->setSpacing(6);

    QLabel *lblMeta1 = new QLabel(QString("%1 v%2").arg(trUi("软件版本：", "Version:"), QApplication::applicationVersion()), metaCard);
#ifndef PERSONAL_EDITION
    QLabel *lblMeta2 = new QLabel(trUi("开源协议：GNU General Public License v3.0 (GPL-3.0)", "License: GNU General Public License v3.0 (GPL-3.0)"), metaCard);
    QLabel *lblMeta3 = new QLabel(trUi("版权所有：Copyright (C) 2026 mhlicq (mhlicq@163.com)", "Copyright (C) 2026 mhlicq (mhlicq@163.com)"), metaCard);
    QLabel *lblMeta4 = new QLabel(QString("%1 C++ / Qt %2 + Npcap  |  %3").arg(trUi("开发框架：", "Stack:"), QT_VERSION_STR, QSysInfo::prettyProductName()), metaCard);
    for (QLabel *l : {lblMeta1, lblMeta2, lblMeta3, lblMeta4}) {
        l->setStyleSheet(QString("color: %1; font-size: 12px;").arg(m_palette.labelMuted));
        metaLayout->addWidget(l);
    }
#else
    QLabel *lblMeta4 = new QLabel(QString("%1 C++ / Qt %2 + Npcap  |  %3").arg(trUi("开发框架：", "Stack:"), QT_VERSION_STR, QSysInfo::prettyProductName()), metaCard);
    for (QLabel *l : {lblMeta1, lblMeta4}) {
        l->setStyleSheet(QString("color: %1; font-size: 12px;").arg(m_palette.labelMuted));
        metaLayout->addWidget(l);
    }
#endif

    layout->addWidget(lblName);
    layout->addWidget(lblDesc);
    layout->addWidget(metaCard);
    layout->addStretch();
    return page;
}

QPixmap HelpDialog::loadOrBuildQrPixmap(const QString &fileName, const QColor &brandColor, const QString &hintText)
{
    QStringList searchPaths = {
        ":/resources/" + fileName,
        QCoreApplication::applicationDirPath() + "/" + fileName,
        QCoreApplication::applicationDirPath() + "/赞赏码.png",
        QCoreApplication::applicationDirPath() + "/赞赏码.jpg",
        QCoreApplication::applicationDirPath() + "/resources/" + fileName,
        QDir::current().filePath(fileName),
        QDir::current().filePath("resources/" + fileName)
    };

    for (const QString &path : searchPaths) {
        if (path.startsWith(":/") || QFileInfo::exists(path)) {
            QPixmap pix(path);
            if (!pix.isNull()) {
                return pix.scaled(210, 210, Qt::KeepAspectRatio, Qt::SmoothTransformation);
            }
        }
    }

    QPixmap pix(154, 154);
    pix.fill(Qt::white);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing, false);

    auto drawFinder = [&p, &brandColor](int x, int y) {
        p.fillRect(x, y, 36, 36, QColor("#1f2328"));
        p.fillRect(x + 5, y + 5, 26, 26, Qt::white);
        p.fillRect(x + 10, y + 10, 16, 16, brandColor);
    };
    drawFinder(10, 10);
    drawFinder(108, 10);
    drawFinder(10, 108);

    p.setBrush(QColor("#2c323b"));
    p.setPen(Qt::NoPen);
    const int pattern[8][2] = {
        {56, 14}, {74, 24}, {60, 42}, {16, 62},
        {42, 68}, {114, 62}, {62, 114}, {96, 118}
    };
    for (int i = 0; i < 8; ++i) {
        p.drawRect(pattern[i][0], pattern[i][1], 14, 10);
    }

    p.fillRect(24, 60, 106, 34, QColor(255, 255, 255, 235));
    p.setPen(brandColor);
    p.drawRect(24, 60, 106, 34);
    p.setFont(QFont("Microsoft YaHei UI", 8, QFont::Bold));
    p.drawText(QRect(24, 60, 106, 18), Qt::AlignCenter, hintText);
    p.setPen(QColor("#57606a"));
    p.setFont(QFont("Consolas", 7));
    p.drawText(QRect(24, 76, 106, 16), Qt::AlignCenter, fileName);

    return pix;
}
