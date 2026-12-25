// Copyright (C) 2026 mhlicq <mhlicq@163.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QApplication>
#include <QSettings>
#include "mainwindow.h"
#include "theme_manager.h"

int main(int argc, char *argv[])
{
#if QT_VERSION >= QT_VERSION_CHECK(5, 6, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif

    QApplication app(argc, argv);
    app.setApplicationName("MacEthernetStudio");
    app.setApplicationVersion("2.1.0");
    app.setOrganizationName("FPGA_Research");

    QSettings settings;
    AppTheme initialTheme = themeFromKey(settings.value("ui/theme", "classic-light").toString());
    app.setStyleSheet(getThemeStyleSheet(initialTheme));

    MainWindow w;
    w.show();

    return app.exec();
}
