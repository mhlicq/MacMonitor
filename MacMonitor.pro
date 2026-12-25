QT       += core gui widgets network svg

TARGET = MacMonitor
TEMPLATE = app

CONFIG += c++11

SOURCES += \
    src/main.cpp \
    src/mainwindow.cpp \
    src/pcap_driver.cpp \
    src/ethernet_frame.cpp \
    src/hex_viewer.cpp \
    src/pcap_writer.cpp \
    src/stream_logger.cpp \
    src/help_dialog.cpp

HEADERS += \
    src/mainwindow.h \
    src/pcap_driver.h \
    src/ethernet_frame.h \
    src/hex_viewer.h \
    src/pcap_writer.h \
    src/dark_style.h \
    src/theme_manager.h \
    src/help_dialog.h \
    src/stream_logger.h

RESOURCES += \
    resources.qrc

RC_ICONS = resources/app.ico

VERSION = 2.1.0
QMAKE_TARGET_PRODUCT = "MacMonitor"
QMAKE_TARGET_DESCRIPTION = "MAC Layer Ethernet Capture and Frame Generator"
QMAKE_TARGET_COMPANY = "mhlicq (mhlicq@163.com)"
QMAKE_TARGET_COPYRIGHT = "Copyright (C) 2026 mhlicq (mhlicq@163.com) - GNU GPL v3.0"

INCLUDEPATH += src

LIBS += -lws2_32 -liphlpapi

static {
    QTPLUGIN += qsvg qsvgicon
    QMAKE_LFLAGS += -static -static-libgcc -static-libstdc++
}

