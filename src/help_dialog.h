// Copyright (C) 2026 mhlicq <mhlicq@163.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef HELP_DIALOG_H
#define HELP_DIALOG_H

#include <QDialog>
#include <QTabWidget>
#include "theme_manager.h"

class HelpDialog : public QDialog
{
    Q_OBJECT

public:
    explicit HelpDialog(const ThemePalette &palette,
                        const QString &driverSummary = QString(),
                        AppLang lang = AppLang::ZhCN,
                        QWidget *parent = nullptr);

    void selectTab(int index); // 0 = 作者联系方式, 1 = 赞赏支持, 2 = 关于

private:
    QWidget *createContactTab();
    QWidget *createDonateTab();
    QWidget *createAboutTab();
    QPixmap loadOrBuildQrPixmap(const QString &fileName, const QColor &brandColor, const QString &hintText);
    inline QString trUi(const QString &zh, const QString &en) const { return (m_lang == AppLang::EnUS) ? en : zh; }

    ThemePalette m_palette;
    QString m_driverSummary;
    AppLang m_lang;
    QTabWidget *m_tabs;
};

#endif // HELP_DIALOG_H
