// Copyright (C) 2026 mhlicq <mhlicq@163.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QComboBox>
#include <QPushButton>
#include <QCheckBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QTableWidget>
#include <QTreeWidget>
#include <QSpinBox>
#include <QRadioButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QStatusBar>
#include <QTabWidget>
#include <QStackedWidget>
#include <QAction>
#include <QActionGroup>
#include <QTimer>
#include <QList>
#include <QElapsedTimer>
#include "pcap_driver.h"
#include "ethernet_frame.h"
#include "hex_viewer.h"
#include "stream_logger.h"
#include "pcap_writer.h"
#include "theme_manager.h"

enum class LayoutMode {
    SplitLeftRight = 0,
    Tabbed = 1
};

struct FilterRowWidget {
    QWidget *container = nullptr;
    QLabel *lblTitle = nullptr;
    QComboBox *comboTemplate = nullptr;
    QLineEdit *editFilter = nullptr;
    QPushButton *btnAdd = nullptr;
    QPushButton *btnRemove = nullptr;
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    // Device & Capture control
    void onRefreshInterfaces();
    void onInterfaceSelectionChanged(int index);
    void onStartStopCapture();
    void onClearPackets();
    void onSavePcap();
    void onSavePayload();
    void onExportCsv();

    // Packet reception
    void onFrameReceived(const QByteArray &data, qint64 sec, qint64 usec);
    void onDriverStatus(const QString &msg);
    void onBatchUiUpdate();

    // Selection & details
    void onPacketTableSelectionChanged();
    void onDetailTreeItemClicked(QTreeWidgetItem *item, int column);
    void onFilterChanged();
    void addFilterRow(int templateIdx = 0, const QString &text = "");
    void removeFilterRow(struct FilterRowWidget *row);
    void setOrAddFilter(int templateIdx, const QString &text);

    // Packet transmission
    void onSendSinglePacket();
    void onResetTxCount();
    void onLoopSendToggled(bool checked);
    void onLoopSendTimer();
    void onFillNicMac();
    void onFillBroadcastMac();
    void onGeneratePayloadCounter();
    void onGeneratePayloadRandom();
    void onTxProtocolChanged(int index);
    void onPayloadModeChanged(bool asciiMode);

    // Statistics timer
    void onStatsTimer();

    // Data file loading
    void onLoadDatFile();
    void onClearDatFile();

    // Live Stream Logging
    void onToggleLiveSave();
    void onBrowseLiveDir();
    void onLiveLogStopped(quint64 totalPackets, quint64 totalBytes);
    void onLiveLogError(const QString &err);

    // Theme, Layout, Language & Help
    void applyTheme(AppTheme theme);
    void applyLayoutMode(LayoutMode mode);
    void applyLanguage(AppLang lang);
    void openHelpDialog(int initialTab);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;

private:
    void setupMenuBar();
    void setupUi();
    void setupTxPanel(QWidget *parent);
    void setupRxPanel(QWidget *parent);
    void setupTreePanel(QWidget *parent);
    void setupHexPanel(QWidget *parent);
    void setupStatusBar();

    void stylePacketRow(int row, const EthernetFrame &frame);
    void recolorAllPacketRows();
    void refreshThemeDynamicStyles();
    inline QString trUi(const QString &zh, const QString &en) const { return (m_lang == AppLang::EnUS) ? en : zh; }

    void updateFilterRowUi();
    void populateFilterTemplateCombo(QComboBox *combo);
    void onFilterRowTemplateChanged(struct FilterRowWidget *row, int index);

    bool applyFilter(const EthernetFrame &frame);
    QList<EthernetFrame> getFilteredFrames() const;
    QByteArray parsePayloadInput();
    QByteArray buildTxFrame(const QByteArray &appPayload) const;
    void updateDatFileInfoDisplay();
    void sendOnePacketStep();
    void startLoopSending();
    void stopLoopSending();
    void setTxStatus(const QString &mainMsg, const QString &subMsg = QString(), const QString &colorHex = "#94a3b8", bool notifyStatusBar = false);

    // Driver & Engine
    PcapDriver *m_driver;
    StreamLogger *m_streamLogger;
    QList<NetInterfaceInfo> m_interfaces;
    QList<EthernetFrame> m_allFrames;
    QList<EthernetFrame> m_pendingFrames;
    QMutex m_frameMutex;

    // UI Widgets - Top / Controls
    QWidget *m_topBarLeftWidget;
    QLabel *m_lblAdapter;
    QStackedWidget *m_viewStack;
    QSplitter *m_mainSplitter;
    QTabWidget *m_mainTabWidget;
    QWidget *m_txContainer;
    QWidget *m_rxContainer;
    QComboBox *m_comboAdapters;
    QPushButton *m_btnRefresh;
    QCheckBox *m_chkPromisc;
    QPushButton *m_btnStartStop;
    QPushButton *m_btnSavePcap;

    // Theme, Layout & Language state
    AppTheme m_currentTheme;
    ThemePalette m_palette;
    LayoutMode m_layoutMode;
    AppLang m_lang;
    QMenu *m_menuFile;
    QMenu *m_menuCapture;
    QMenu *m_menuView;
    QMenu *m_menuTheme;
    QMenu *m_menuLayout;
    QMenu *m_menuLang;
    QMenu *m_menuHelp;
    QAction *m_actSavePcap;
    QAction *m_actSavePayload;
    QAction *m_actExportCsv;
    QAction *m_actExit;
    QAction *m_actStartStop;
    QAction *m_actRefreshNic;
    QAction *m_actClearPkts;
    QAction *m_actThemeClassic;
    QAction *m_actThemeDark;
    QAction *m_actThemeAzure;
    QAction *m_actThemeCompact;
    QAction *m_actLayoutSplit;
    QAction *m_actLayoutTab;
    QAction *m_actLangZh;
    QAction *m_actLangEn;
    QAction *m_actContact;
    QAction *m_actDonate;
    QAction *m_actAbout;

    // Real-time Stream Logging (Top Bar)
    QPushButton *m_btnBrowseLiveDir;
    QLineEdit *m_editLiveDir;
    QPushButton *m_btnToggleLiveSave;

    // UI Widgets - Tx Panel
    QLabel *m_lblProtoMode;
    QComboBox *m_comboTxProto;
    QStackedWidget *m_txProtoStack;
    // UDP / Multicast fields
    QLineEdit *m_editUdpSrcIp;
    QLineEdit *m_editUdpDstIp;
    QSpinBox *m_spinUdpSrcPort;
    QSpinBox *m_spinUdpDstPort;
    QSpinBox *m_spinUdpTtl;
    QLabel *m_lblUdpMcastHint;
    // TCP fields
    QLineEdit *m_editTcpSrcIp;
    QLineEdit *m_editTcpDstIp;
    QSpinBox *m_spinTcpSrcPort;
    QSpinBox *m_spinTcpDstPort;
    QSpinBox *m_spinTcpSeq;
    QSpinBox *m_spinTcpAck;
    QCheckBox *m_chkTcpSyn;
    QCheckBox *m_chkTcpAck;
    QCheckBox *m_chkTcpPsh;
    QCheckBox *m_chkTcpFin;
    QCheckBox *m_chkTcpRst;
    // ARP fields
    QComboBox *m_comboArpOp;
    QLineEdit *m_editArpSenderIp;
    QLineEdit *m_editArpTargetIp;
    QLineEdit *m_editArpTargetMac;

    QLabel *m_lblDst;
    QLabel *m_lblSrc;
    QLabel *m_lblType;
    QLabel *m_lblPayload;
    QLabel *m_lblDatTag;
    QLineEdit *m_editDstMac;
    QLineEdit *m_editSrcMac;
    QComboBox *m_comboEtherType;
    QRadioButton *m_radioHexPayload;
    QRadioButton *m_radioAsciiPayload;
    QPlainTextEdit *m_editPayload;
    QPushButton *m_btnLoadDat;
    QWidget *m_datBanner;
    QLabel *m_lblDatInfo;
    QCheckBox *m_chkDatFragment;
    QSpinBox *m_spinDatChunkSize;
    QPushButton *m_btnClearDat;
    QByteArray m_datFileData;
    QString m_datFilePath;
    int m_datSendOffset;
    QByteArray m_cachedHexBytes;
    bool m_asciiEditedByUser;
    QPushButton *m_btnBcast;
    QPushButton *m_btnNicMac;
    QPushButton *m_btnGenCounter;
    QPushButton *m_btnGenRandom;
    QPushButton *m_btnClearPayload;
    QLabel *m_lblInterval;
    QLabel *m_lblLoopCount;
    QPushButton *m_btnClearRx;
    QCheckBox *m_chkPadTo60;
    QPushButton *m_btnSend;
    QPushButton *m_btnResetTxCount;
    QCheckBox *m_chkLoopSend;
    QSpinBox *m_spinInterval;
    QSpinBox *m_spinLoopCount;
    QLabel *m_lblTxStatus;
    QTimer *m_loopSendTimer;
    int m_loopSentCount;

    // UI Widgets - Rx Panel
    QVBoxLayout *m_filterRowsLayout;
    QList<struct FilterRowWidget*> m_filterRows;
    const int MAX_FILTER_ROWS = 4;
    QLabel *m_lblMaxRows;
    QCheckBox *m_chkAutoScroll;
    QSpinBox *m_spinMaxDisplayRows;
    QTableWidget *m_tablePackets;
    QLabel *m_lblFilterInfo;

    // UI Widgets - Details & Hex
    QTreeWidget *m_treeDetails;
    HexViewer *m_hexViewer;

    // UI Widgets - Status Bar
    QLabel *m_statusDriver;
    QLabel *m_statusRxStats;
    QLabel *m_statusTxStats;
    QLabel *m_statusLiveLog;
    QLabel *m_statusRate;

    // Timers & Stats
    QTimer *m_uiBatchTimer;
    QTimer *m_statsTimer;
    QElapsedTimer m_statsElapsed;
    quint64 m_totalRxPackets;
    quint64 m_totalRxBytes;
    quint64 m_lastRxPackets;
    quint64 m_lastRxBytes;

    quint64 m_totalTxPackets;
    quint64 m_totalTxBytes;
    quint64 m_lastTxPackets;
    quint64 m_lastTxBytes;
};

#endif // MAINWINDOW_H
