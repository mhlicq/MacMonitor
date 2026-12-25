// Copyright (C) 2026 mhlicq <mhlicq@163.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "mainwindow.h"
#include "help_dialog.h"
#include <QApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QSplitter>
#include <QHeaderView>
#include <QMessageBox>
#include <QFileDialog>
#include <QRandomGenerator>
#include <QMenu>
#include <QMenuBar>
#include <QAction>
#include <QActionGroup>
#include <QClipboard>
#include <QScrollBar>
#include <QStatusBar>
#include <QSettings>
#include <QStyledItemDelegate>
#include <QRegularExpression>
#include <QPainter>
#include <QDesktopServices>
#include <QUrl>
#include <QDebug>


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_driver(new PcapDriver(this))
    , m_streamLogger(new StreamLogger(this))
    , m_topBarLeftWidget(nullptr)
    , m_lblAdapter(nullptr)
    , m_viewStack(nullptr)
    , m_mainSplitter(nullptr)
    , m_mainTabWidget(nullptr)
    , m_txContainer(nullptr)
    , m_rxContainer(nullptr)
    , m_currentTheme(AppTheme::ClassicLight)
    , m_palette(getThemePalette(AppTheme::ClassicLight))
    , m_layoutMode(LayoutMode::Tabbed)
    , m_lang(AppLang::ZhCN)
    , m_menuFile(nullptr)
    , m_menuCapture(nullptr)
    , m_menuView(nullptr)
    , m_menuTheme(nullptr)
    , m_menuLayout(nullptr)
    , m_menuLang(nullptr)
    , m_menuHelp(nullptr)
    , m_actSavePcap(nullptr)
    , m_actSavePayload(nullptr)
    , m_actExportCsv(nullptr)
    , m_actExit(nullptr)
    , m_actStartStop(nullptr)
    , m_actRefreshNic(nullptr)
    , m_actClearPkts(nullptr)
    , m_actThemeClassic(nullptr)
    , m_actThemeDark(nullptr)
    , m_actThemeAzure(nullptr)
    , m_actThemeCompact(nullptr)
    , m_actLayoutSplit(nullptr)
    , m_actLayoutTab(nullptr)
    , m_actLangZh(nullptr)
    , m_actLangEn(nullptr)
    , m_actContact(nullptr)
    , m_actDonate(nullptr)
    , m_actAbout(nullptr)
    , m_btnBcast(nullptr)
    , m_btnNicMac(nullptr)
    , m_btnGenCounter(nullptr)
    , m_btnGenRandom(nullptr)
    , m_btnClearPayload(nullptr)
    , m_lblInterval(nullptr)
    , m_lblLoopCount(nullptr)
    , m_btnClearRx(nullptr)
    , m_lblProtoMode(nullptr)
    , m_comboTxProto(nullptr)
    , m_txProtoStack(nullptr)
    , m_editUdpSrcIp(nullptr)
    , m_editUdpDstIp(nullptr)
    , m_spinUdpSrcPort(nullptr)
    , m_spinUdpDstPort(nullptr)
    , m_spinUdpTtl(nullptr)
    , m_lblUdpMcastHint(nullptr)
    , m_editTcpSrcIp(nullptr)
    , m_editTcpDstIp(nullptr)
    , m_spinTcpSrcPort(nullptr)
    , m_spinTcpDstPort(nullptr)
    , m_spinTcpSeq(nullptr)
    , m_spinTcpAck(nullptr)
    , m_chkTcpSyn(nullptr)
    , m_chkTcpAck(nullptr)
    , m_chkTcpPsh(nullptr)
    , m_chkTcpFin(nullptr)
    , m_chkTcpRst(nullptr)
    , m_comboArpOp(nullptr)
    , m_editArpSenderIp(nullptr)
    , m_editArpTargetIp(nullptr)
    , m_editArpTargetMac(nullptr)
    , m_lblDst(nullptr)
    , m_lblSrc(nullptr)
    , m_lblType(nullptr)
    , m_lblPayload(nullptr)
    , m_lblDatTag(nullptr)
    , m_datSendOffset(0)
    , m_asciiEditedByUser(false)
    , m_loopSendTimer(nullptr)
    , m_loopSentCount(0)
    , m_lblMaxRows(nullptr)
    , m_totalRxPackets(0)
    , m_totalRxBytes(0)
    , m_lastRxPackets(0)
    , m_lastRxBytes(0)
    , m_totalTxPackets(0)
    , m_totalTxBytes(0)
    , m_lastTxPackets(0)
    , m_lastTxBytes(0)
{
    setWindowTitle("MAC层数据收发系统");
    setWindowIcon(QIcon(":/resources/icons/app_icon.svg"));
    resize(1400, 890);

    QSettings settings;
    m_currentTheme = themeFromKey(settings.value("ui/theme", "classic-light").toString());
    m_palette = getThemePalette(m_currentTheme);
    int savedLayout = settings.value("ui/layout_v2", static_cast<int>(LayoutMode::Tabbed)).toInt();
    m_layoutMode = (savedLayout == static_cast<int>(LayoutMode::SplitLeftRight)) ? LayoutMode::SplitLeftRight : LayoutMode::Tabbed;
    QString savedLang = settings.value("ui/lang", "zh_CN").toString();
    m_lang = (savedLang == "en_US") ? AppLang::EnUS : AppLang::ZhCN;

    setupMenuBar();
    setupUi();
    setupStatusBar();
    applyTheme(m_currentTheme);
    applyLayoutMode(m_layoutMode);
    applyLanguage(m_lang);

    // Driver signals
    connect(m_driver, &PcapDriver::frameReceived, this, &MainWindow::onFrameReceived);
    connect(m_driver, &PcapDriver::statusMessage, this, &MainWindow::onDriverStatus);
    connect(m_driver, &PcapDriver::captureStopped, this, [this]() {
        m_btnStartStop->setText(" 启动监听 ");
        m_btnStartStop->setIcon(QIcon(":/resources/icons/start.svg"));
        m_btnStartStop->setObjectName("btnStart");
        m_btnStartStop->setStyle(m_btnStartStop->style());
        m_comboAdapters->setEnabled(true);
        m_btnRefresh->setEnabled(true);
        m_chkPromisc->setEnabled(true);
        m_statusDriver->setText(" 状态: 已停止");
    });

    // Stream logger signals
    connect(m_streamLogger, &StreamLogger::logStopped, this, &MainWindow::onLiveLogStopped);
    connect(m_streamLogger, &StreamLogger::logError, this, &MainWindow::onLiveLogError);

    // UI Batch Refresh Timer (40ms = 25 FPS for smooth packet streaming)
    m_uiBatchTimer = new QTimer(this);
    connect(m_uiBatchTimer, &QTimer::timeout, this, &MainWindow::onBatchUiUpdate);
    m_uiBatchTimer->start(40);

    // Stats Timer (1s interval)
    m_statsTimer = new QTimer(this);
    connect(m_statsTimer, &QTimer::timeout, this, &MainWindow::onStatsTimer);
    m_statsTimer->start(1000);
    m_statsElapsed.start();

    // Loop Send Timer
    m_loopSendTimer = new QTimer(this);
    connect(m_loopSendTimer, &QTimer::timeout, this, &MainWindow::onLoopSendTimer);

    // Initial load
    onRefreshInterfaces();
}

MainWindow::~MainWindow()
{
    if (m_streamLogger && m_streamLogger->isLogging()) {
        m_streamLogger->stopLogging();
    }
    if (m_driver) {
        m_driver->closeDevice();
    }
}

void MainWindow::setupMenuBar()
{
    QMenuBar *mb = menuBar();

    // 1. 文件(F)
    m_menuFile = mb->addMenu("文件(&F)");
    m_actSavePcap = m_menuFile->addAction("保存捕获为 PCAP...");
    m_actSavePayload = m_menuFile->addAction("导出有效载荷数据...");
    m_actExportCsv = m_menuFile->addAction("导出报文列表为 CSV...");
    m_menuFile->addSeparator();
    m_actExit = m_menuFile->addAction("退出(&X)");
    connect(m_actSavePcap, &QAction::triggered, this, &MainWindow::onSavePcap);
    connect(m_actSavePayload, &QAction::triggered, this, &MainWindow::onSavePayload);
    connect(m_actExportCsv, &QAction::triggered, this, &MainWindow::onExportCsv);
    connect(m_actExit, &QAction::triggered, this, &QWidget::close);

    // 2. 捕获(C)
    m_menuCapture = mb->addMenu("捕获(&C)");
    m_actStartStop = m_menuCapture->addAction("启动 / 停止监听");
    m_actRefreshNic = m_menuCapture->addAction("刷新系统网卡列表");
    m_menuCapture->addSeparator();
    m_actClearPkts = m_menuCapture->addAction("清空当前报文列表");
    connect(m_actStartStop, &QAction::triggered, this, &MainWindow::onStartStopCapture);
    connect(m_actRefreshNic, &QAction::triggered, this, &MainWindow::onRefreshInterfaces);
    connect(m_actClearPkts, &QAction::triggered, this, &MainWindow::onClearPackets);

    // 3. 视图(V) — 主题 + 布局 + 语言
    m_menuView = mb->addMenu("视图(&V)");

    m_menuTheme = m_menuView->addMenu("界面风格 (Wireshark 主题)");
    QActionGroup *themeGroup = new QActionGroup(this);
    themeGroup->setExclusive(true);

    m_actThemeClassic = m_menuTheme->addAction("风格 A · 经典 Wireshark 亮白");
    m_actThemeDark = m_menuTheme->addAction("风格 B · Wireshark 4 暗黑工程");
    m_actThemeAzure = m_menuTheme->addAction("风格 C · 工业清爽蓝灰");
    m_actThemeCompact = m_menuTheme->addAction("风格 D · 深蓝顶栏高密度版");

    for (QAction *a : {m_actThemeClassic, m_actThemeDark, m_actThemeAzure, m_actThemeCompact}) {
        a->setCheckable(true);
        themeGroup->addAction(a);
    }
    connect(m_actThemeClassic, &QAction::triggered, this, [this]() { applyTheme(AppTheme::ClassicLight); });
    connect(m_actThemeDark, &QAction::triggered, this, [this]() { applyTheme(AppTheme::WiresharkDark); });
    connect(m_actThemeAzure, &QAction::triggered, this, [this]() { applyTheme(AppTheme::AzureIndustrial); });
    connect(m_actThemeCompact, &QAction::triggered, this, [this]() { applyTheme(AppTheme::CompactNavy); });

    m_menuView->addSeparator();

    m_menuLayout = m_menuView->addMenu("页面布局模式");
    QActionGroup *layoutGroup = new QActionGroup(this);
    layoutGroup->setExclusive(true);

    m_actLayoutTab = m_menuLayout->addAction("标签模式");
    m_actLayoutSplit = m_menuLayout->addAction("分栏模式");
    m_actLayoutTab->setCheckable(true);
    m_actLayoutSplit->setCheckable(true);
    layoutGroup->addAction(m_actLayoutTab);
    layoutGroup->addAction(m_actLayoutSplit);

    connect(m_actLayoutSplit, &QAction::triggered, this, [this]() { applyLayoutMode(LayoutMode::SplitLeftRight); });
    connect(m_actLayoutTab, &QAction::triggered, this, [this]() { applyLayoutMode(LayoutMode::Tabbed); });

    m_menuView->addSeparator();

    m_menuLang = m_menuView->addMenu("语言 / Language");
    QActionGroup *langGroup = new QActionGroup(this);
    langGroup->setExclusive(true);
    m_actLangZh = m_menuLang->addAction("简体中文");
    m_actLangEn = m_menuLang->addAction("English");
    m_actLangZh->setCheckable(true);
    m_actLangEn->setCheckable(true);
    langGroup->addAction(m_actLangZh);
    langGroup->addAction(m_actLangEn);
    connect(m_actLangZh, &QAction::triggered, this, [this]() { applyLanguage(AppLang::ZhCN); });
    connect(m_actLangEn, &QAction::triggered, this, [this]() { applyLanguage(AppLang::EnUS); });

    // 4. 帮助与关于(H)
    m_menuHelp = mb->addMenu("帮助与关于(&H)");
#ifndef PERSONAL_EDITION
    m_actContact = m_menuHelp->addAction("👤 作者联系方式...");
    m_actDonate = m_menuHelp->addAction("☕ 赞赏支持 (扫码付款)...");
    m_menuHelp->addSeparator();
    connect(m_actContact, &QAction::triggered, this, [this]() { openHelpDialog(0); });
    connect(m_actDonate, &QAction::triggered, this, [this]() { openHelpDialog(1); });
#endif
    m_actAbout = m_menuHelp->addAction("ℹ️ 关于");
    connect(m_actAbout, &QAction::triggered, this, [this]() { openHelpDialog(2); });
}

void MainWindow::setupUi()
{
    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(10, 8, 10, 8);
    mainLayout->setSpacing(6);

    // 1. TOP BAR (第一排: 独立通栏网卡与抓包控制)
    QWidget *topBar = new QWidget(centralWidget);
    topBar->setObjectName("topBarWidget");
    QHBoxLayout *topBarLayout = new QHBoxLayout(topBar);
    topBarLayout->setContentsMargins(0, 0, 0, 0);
    topBarLayout->setSpacing(0);

    // Top Bar Left Section (Synchronized with Left Tx Panel in Split mode, expands cleanly in Tabbed mode)
    m_topBarLeftWidget = new QWidget(topBar);
    m_topBarLeftWidget->setObjectName("topBarLeftWidget");
    QHBoxLayout *devLayout = new QHBoxLayout(m_topBarLeftWidget);
    devLayout->setContentsMargins(10, 5, 6, 5);
    devLayout->setSpacing(6);

    m_lblAdapter = new QLabel("网卡选择:", m_topBarLeftWidget);
    m_lblAdapter->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_lblAdapter->setStyleSheet("font-weight: 700; color: #1679a7;");

    m_comboAdapters = new QComboBox(m_topBarLeftWidget);
    m_comboAdapters->setItemDelegate(new QStyledItemDelegate(m_comboAdapters));
    m_comboAdapters->view()->setTextElideMode(Qt::ElideNone);
    m_comboAdapters->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_comboAdapters->setMinimumWidth(220);
    connect(m_comboAdapters, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onInterfaceSelectionChanged);

    m_btnRefresh = new QPushButton(" 刷新", m_topBarLeftWidget);
    m_btnRefresh->setIcon(QIcon(":/resources/icons/refresh.svg"));
    m_btnRefresh->setObjectName("btnActionSecondary");
    m_btnRefresh->setMinimumWidth(84);
    m_btnRefresh->setToolTip("重新扫描并刷新系统可用网卡列表");
    connect(m_btnRefresh, &QPushButton::clicked, this, &MainWindow::onRefreshInterfaces);

    devLayout->addWidget(m_lblAdapter);
    devLayout->addWidget(m_comboAdapters, 1);
    devLayout->addWidget(m_btnRefresh);
    topBarLayout->addWidget(m_topBarLeftWidget, 5);

    // Top Bar Right Section (Capture Actions)
    QWidget *topBarRightWidget = new QWidget(topBar);
    topBarRightWidget->setObjectName("topBarRightWidget");
    QHBoxLayout *actionLayout = new QHBoxLayout(topBarRightWidget);
    actionLayout->setContentsMargins(6, 5, 10, 5);
    actionLayout->setSpacing(6);

    m_chkPromisc = new QCheckBox("混杂模式", topBarRightWidget);
    m_chkPromisc->setChecked(true);
    m_chkPromisc->setToolTip("开启混杂模式将捕获流经该网卡的所有以太网帧");

    m_btnStartStop = new QPushButton(" 启动监听", topBarRightWidget);
    m_btnStartStop->setObjectName("btnStart");
    m_btnStartStop->setIcon(QIcon(":/resources/icons/start.svg"));
    m_btnStartStop->setIconSize(QSize(16, 16));
    connect(m_btnStartStop, &QPushButton::clicked, this, &MainWindow::onStartStopCapture);

    m_btnSavePcap = new QPushButton(" 保存 PCAP", topBarRightWidget);
    m_btnSavePcap->setObjectName("btnSavePcap");
    m_btnSavePcap->setIcon(QIcon(":/resources/icons/save.svg"));
    m_btnSavePcap->setToolTip("保存捕获到的报文为标准 PCAP 抓包文件（可用 Wireshark 直接打开）");
    connect(m_btnSavePcap, &QPushButton::clicked, this, &MainWindow::onSavePcap);

    // Live Stream Logging controls (Browse folder + Path display + Save button)
    m_btnBrowseLiveDir = new QPushButton(" 浏览...", topBarRightWidget);
    m_btnBrowseLiveDir->setIcon(QIcon(":/resources/icons/save.svg"));
    m_btnBrowseLiveDir->setMinimumWidth(84);
    m_btnBrowseLiveDir->setToolTip("选择数据保存的目标文件夹");
    connect(m_btnBrowseLiveDir, &QPushButton::clicked, this, &MainWindow::onBrowseLiveDir);

    QString defaultDataDir = QDir::current().filePath("data");
    QDir dataDir(defaultDataDir);
    if (!dataDir.exists()) {
        dataDir.mkpath(".");
    }

    m_editLiveDir = new QLineEdit(topBarRightWidget);
    m_editLiveDir->setText(defaultDataDir);
    m_editLiveDir->setPlaceholderText("文件保存路径...");
    m_editLiveDir->setToolTip(QString("当前数据文件保存路径: %1").arg(defaultDataDir));

    m_btnToggleLiveSave = new QPushButton(" 保存", topBarRightWidget);
    m_btnToggleLiveSave->setObjectName("btnActionPrimary");
    m_btnToggleLiveSave->setIcon(QIcon(":/resources/icons/save.svg"));
    m_btnToggleLiveSave->setMinimumWidth(80);
    m_btnToggleLiveSave->setToolTip("点击开启实时流式保存有效载荷数据（以 年月日-时分秒.dat 命名保存至所选文件夹）");
    connect(m_btnToggleLiveSave, &QPushButton::clicked, this, &MainWindow::onToggleLiveSave);

    actionLayout->addWidget(m_chkPromisc);
    actionLayout->addWidget(m_btnStartStop);
    actionLayout->addWidget(m_btnSavePcap);
    actionLayout->addWidget(m_btnBrowseLiveDir);
    actionLayout->addWidget(m_editLiveDir, 1);
    actionLayout->addWidget(m_btnToggleLiveSave);
    topBarLayout->addWidget(topBarRightWidget, 6);

    mainLayout->addWidget(topBar);

    // 2. MAIN WORKSPACE: Supports switching between Left-Right Split and 2-Tab Mode
    m_viewStack = new QStackedWidget(centralWidget);

    m_mainSplitter = new QSplitter(Qt::Horizontal, m_viewStack);
    m_mainSplitter->setHandleWidth(3);
    m_mainSplitter->setChildrenCollapsible(false);

    m_mainTabWidget = new QTabWidget(m_viewStack);

    m_txContainer = new QWidget(m_mainSplitter);
    setupTxPanel(m_txContainer);

    m_rxContainer = new QWidget(m_mainSplitter);
    QVBoxLayout *rightLayout = new QVBoxLayout(m_rxContainer);
    rightLayout->setContentsMargins(0, 0, 0, 0);

    QSplitter *rightSplitter = new QSplitter(Qt::Vertical, m_rxContainer);
    rightSplitter->setHandleWidth(3);
    rightSplitter->setChildrenCollapsible(false);

    QWidget *rxTableWidget = new QWidget(rightSplitter);
    setupRxPanel(rxTableWidget);
    rightSplitter->addWidget(rxTableWidget);

    QWidget *treeWidget = new QWidget(rightSplitter);
    setupTreePanel(treeWidget);
    rightSplitter->addWidget(treeWidget);

    QWidget *hexWidget = new QWidget(rightSplitter);
    setupHexPanel(hexWidget);
    rightSplitter->addWidget(hexWidget);

    // Default right vertical proportions (Table 46%, Tree 26%, Hex 28%)
    rightSplitter->setStretchFactor(0, 46);
    rightSplitter->setStretchFactor(1, 26);
    rightSplitter->setStretchFactor(2, 28);
    rightSplitter->setSizes({380, 210, 230});

    rightLayout->addWidget(rightSplitter);

    m_mainSplitter->addWidget(m_txContainer);
    m_mainSplitter->addWidget(m_rxContainer);

    // Default left vs right proportions (Left 38%, Right 62%)
    m_mainSplitter->setStretchFactor(0, 38);
    m_mainSplitter->setStretchFactor(1, 62);
    m_mainSplitter->setSizes({540, 860});

    // Real-time synchronization of Top Bar left section with Left Tx panel width!
    connect(m_mainSplitter, &QSplitter::splitterMoved, this, [this](int pos, int index) {
        Q_UNUSED(index);
        if (m_layoutMode == LayoutMode::SplitLeftRight && m_topBarLeftWidget && pos > 300) {
            m_topBarLeftWidget->setFixedWidth(pos);
        }
    });

    m_viewStack->addWidget(m_mainSplitter);
    m_viewStack->addWidget(m_mainTabWidget);

    mainLayout->addWidget(m_viewStack, 1);
    setCentralWidget(centralWidget);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    if (m_layoutMode == LayoutMode::SplitLeftRight && m_mainSplitter && m_topBarLeftWidget && m_mainSplitter->count() > 0) {
        int leftW = m_mainSplitter->widget(0)->width();
        if (leftW > 300) {
            m_topBarLeftWidget->setFixedWidth(leftW);
        }
    }
}

void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);
    QTimer::singleShot(50, this, [this]() {
        if (m_layoutMode == LayoutMode::SplitLeftRight && m_mainSplitter && m_topBarLeftWidget && m_mainSplitter->count() > 0) {
            int leftW = m_mainSplitter->widget(0)->width();
            if (leftW > 300) {
                m_topBarLeftWidget->setFixedWidth(leftW);
            }
        }
    });
}

void MainWindow::setupTxPanel(QWidget *parent)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(parent);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(6);

    QGroupBox *grpTx = new QGroupBox(parent);
    QVBoxLayout *grpLayout = new QVBoxLayout(grpTx);
    grpLayout->setContentsMargins(10, 8, 10, 8);
    grpLayout->setSpacing(7);

    // 1. Header Grid (Protocol Mode, Dst MAC, Src MAC, EtherType)
    QGridLayout *gridHeader = new QGridLayout();
    gridHeader->setHorizontalSpacing(8);
    gridHeader->setVerticalSpacing(7);

    // Row 0: Protocol Mode Selector
    m_lblProtoMode = new QLabel("发送协议 (Proto):", grpTx);
    m_lblProtoMode->setFixedWidth(110);
    m_lblProtoMode->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_comboTxProto = new QComboBox(grpTx);
    m_comboTxProto->setItemDelegate(new QStyledItemDelegate(m_comboTxProto));
    m_comboTxProto->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_comboTxProto->setMinimumContentsLength(10);
    m_comboTxProto->addItem("原始 MAC 帧 (Raw L2)", 0);
    m_comboTxProto->addItem("UDP / IPv4 (自动校验和)", 1);
    m_comboTxProto->addItem("组播 UDP (自动映射 MAC)", 2);
    m_comboTxProto->addItem("TCP / IPv4 (标志位/校验和)", 3);
    m_comboTxProto->addItem("ARP (请求 / 应答帧)", 4);
    connect(m_comboTxProto, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::onTxProtocolChanged);

    gridHeader->addWidget(m_lblProtoMode, 0, 0);
    gridHeader->addWidget(m_comboTxProto, 0, 1, 1, 2);

    // Row 1: Dst MAC & Broadcast
    m_lblDst = new QLabel("目的 MAC (Dst):", grpTx);
    m_lblDst->setFixedWidth(110);
    m_lblDst->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_editDstMac = new QLineEdit("FF:FF:FF:FF:FF:FF", grpTx);
    m_editDstMac->setPlaceholderText("例如: FF:FF:FF:FF:FF:FF");
    m_btnBcast = new QPushButton(" 广播", grpTx);
    m_btnBcast->setIcon(QIcon(":/resources/icons/broadcast.svg"));
    m_btnBcast->setObjectName("btnActionSecondary");
    m_btnBcast->setMinimumWidth(112);
    connect(m_btnBcast, &QPushButton::clicked, this, &MainWindow::onFillBroadcastMac);

    gridHeader->addWidget(m_lblDst, 1, 0);
    gridHeader->addWidget(m_editDstMac, 1, 1);
    gridHeader->addWidget(m_btnBcast, 1, 2);

    // Row 2: Src MAC & NIC MAC
    m_lblSrc = new QLabel("源 MAC (Src):", grpTx);
    m_lblSrc->setFixedWidth(110);
    m_lblSrc->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_editSrcMac = new QLineEdit("00:11:22:33:44:55", grpTx);
    m_editSrcMac->setPlaceholderText("例如: 00:11:22:33:44:55");
    m_btnNicMac = new QPushButton(" 填网卡MAC", grpTx);
    m_btnNicMac->setIcon(QIcon(":/resources/icons/nic.svg"));
    m_btnNicMac->setObjectName("btnActionSecondary");
    m_btnNicMac->setMinimumWidth(112);
    connect(m_btnNicMac, &QPushButton::clicked, this, &MainWindow::onFillNicMac);

    gridHeader->addWidget(m_lblSrc, 2, 0);
    gridHeader->addWidget(m_editSrcMac, 2, 1);
    gridHeader->addWidget(m_btnNicMac, 2, 2);

    // Row 3: EtherType
    m_lblType = new QLabel("以太网类型 (Type):", grpTx);
    m_lblType->setFixedWidth(110);
    m_lblType->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_comboEtherType = new QComboBox(grpTx);
    m_comboEtherType->setItemDelegate(new QStyledItemDelegate(m_comboEtherType));
    m_comboEtherType->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_comboEtherType->setMinimumContentsLength(10);
    m_comboEtherType->setEditable(true);
    m_comboEtherType->addItem("0x0800 (IPv4)");
    m_comboEtherType->addItem("0x88B5 (FPGA 自定义/实验协议 1)");
    m_comboEtherType->addItem("0x88B6 (FPGA 自定义/实验协议 2)");
    m_comboEtherType->addItem("0x0806 (ARP)");
    m_comboEtherType->addItem("0x88F7 (PTP / IEEE 1588 时钟)");
    m_comboEtherType->addItem("0x86DD (IPv6)");
    m_comboEtherType->addItem("0x88E5 (MACsec)");
    m_comboEtherType->addItem("0x88CC (LLDP)");
    m_comboEtherType->setCurrentIndex(0);

    gridHeader->addWidget(m_lblType, 3, 0);
    gridHeader->addWidget(m_comboEtherType, 3, 1, 1, 2);

    grpLayout->addLayout(gridHeader);

    // 1.5 Dynamic Protocol-Specific Parameter Area (compact, hidden in Raw MAC mode, never expands left splitter!)
    m_txProtoStack = new QStackedWidget(grpTx);
    m_txProtoStack->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    m_txProtoStack->setMinimumWidth(0);

    // Page 0: Raw MAC (empty)
    QWidget *pageRaw = new QWidget(m_txProtoStack);
    m_txProtoStack->addWidget(pageRaw);

    // Page 1: UDP / Multicast IPv4
    QWidget *pageUdp = new QWidget(m_txProtoStack);
    QGridLayout *udpGrid = new QGridLayout(pageUdp);
    udpGrid->setContentsMargins(0, 4, 0, 2);
    udpGrid->setHorizontalSpacing(6);
    udpGrid->setVerticalSpacing(6);

    QLabel *lblUdpSrcIp = new QLabel("源 IP:", pageUdp);
    lblUdpSrcIp->setFixedWidth(110);
    lblUdpSrcIp->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_editUdpSrcIp = new QLineEdit("192.168.1.100", pageUdp);
    m_editUdpSrcIp->setMinimumWidth(60);

    QLabel *lblUdpDstIp = new QLabel("目的 IP:", pageUdp);
    lblUdpDstIp->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_editUdpDstIp = new QLineEdit("192.168.1.255", pageUdp);
    m_editUdpDstIp->setMinimumWidth(60);
    connect(m_editUdpDstIp, &QLineEdit::textChanged, this, [this](const QString &text) {
        if (m_comboTxProto && m_comboTxProto->currentIndex() == 2) {
            QString mcastMac = EthernetFrame::multicastIpToMac(text);
            m_editDstMac->setText(mcastMac);
            if (m_lblUdpMcastHint) {
                m_lblUdpMcastHint->setText(QString("组播MAC: %1").arg(mcastMac));
            }
        }
    });

    QLabel *lblUdpSrcPort = new QLabel("端口 / TTL:", pageUdp);
    lblUdpSrcPort->setFixedWidth(110);
    lblUdpSrcPort->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    QHBoxLayout *udpPortRow = new QHBoxLayout();
    udpPortRow->setSpacing(4);
    m_spinUdpSrcPort = new QSpinBox(pageUdp);
    m_spinUdpSrcPort->setRange(1, 65535);
    m_spinUdpSrcPort->setValue(5000);
    m_spinUdpSrcPort->setMaximumWidth(74);
    m_spinUdpDstPort = new QSpinBox(pageUdp);
    m_spinUdpDstPort->setRange(1, 65535);
    m_spinUdpDstPort->setValue(5001);
    m_spinUdpDstPort->setMaximumWidth(74);
    QLabel *lblTtl = new QLabel("TTL:", pageUdp);
    m_spinUdpTtl = new QSpinBox(pageUdp);
    m_spinUdpTtl->setRange(1, 255);
    m_spinUdpTtl->setValue(64);
    m_spinUdpTtl->setFixedWidth(54);
    m_lblUdpMcastHint = new QLabel("", pageUdp);
    m_lblUdpMcastHint->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_lblUdpMcastHint->setMinimumWidth(0);
    udpPortRow->addWidget(m_spinUdpSrcPort);
    udpPortRow->addWidget(new QLabel("→", pageUdp));
    udpPortRow->addWidget(m_spinUdpDstPort);
    udpPortRow->addSpacing(4);
    udpPortRow->addWidget(lblTtl);
    udpPortRow->addWidget(m_spinUdpTtl);
    udpPortRow->addWidget(m_lblUdpMcastHint, 1);

    udpGrid->addWidget(lblUdpSrcIp, 0, 0);
    udpGrid->addWidget(m_editUdpSrcIp, 0, 1);
    udpGrid->addWidget(lblUdpDstIp, 0, 2);
    udpGrid->addWidget(m_editUdpDstIp, 0, 3);
    udpGrid->addWidget(lblUdpSrcPort, 1, 0);
    udpGrid->addLayout(udpPortRow, 1, 1, 1, 3);
    m_txProtoStack->addWidget(pageUdp);

    // Page 2: TCP / IPv4
    QWidget *pageTcp = new QWidget(m_txProtoStack);
    QGridLayout *tcpGrid = new QGridLayout(pageTcp);
    tcpGrid->setContentsMargins(0, 4, 0, 2);
    tcpGrid->setHorizontalSpacing(6);
    tcpGrid->setVerticalSpacing(6);

    QLabel *lblTcpSrcIp = new QLabel("源 IP:", pageTcp);
    lblTcpSrcIp->setFixedWidth(110);
    lblTcpSrcIp->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_editTcpSrcIp = new QLineEdit("192.168.1.100", pageTcp);
    m_editTcpSrcIp->setMinimumWidth(60);

    QLabel *lblTcpDstIp = new QLabel("目的 IP:", pageTcp);
    lblTcpDstIp->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_editTcpDstIp = new QLineEdit("192.168.1.1", pageTcp);
    m_editTcpDstIp->setMinimumWidth(60);

    QLabel *lblTcpPorts = new QLabel("端口 / 序号:", pageTcp);
    lblTcpPorts->setFixedWidth(110);
    lblTcpPorts->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    QHBoxLayout *tcpPortRow = new QHBoxLayout();
    tcpPortRow->setSpacing(4);
    m_spinTcpSrcPort = new QSpinBox(pageTcp);
    m_spinTcpSrcPort->setRange(1, 65535);
    m_spinTcpSrcPort->setValue(12345);
    m_spinTcpSrcPort->setMaximumWidth(68);
    m_spinTcpDstPort = new QSpinBox(pageTcp);
    m_spinTcpDstPort->setRange(1, 65535);
    m_spinTcpDstPort->setValue(80);
    m_spinTcpDstPort->setMaximumWidth(68);
    m_spinTcpSeq = new QSpinBox(pageTcp);
    m_spinTcpSeq->setRange(0, 2147483647);
    m_spinTcpSeq->setValue(1);
    m_spinTcpSeq->setMaximumWidth(70);
    m_spinTcpAck = new QSpinBox(pageTcp);
    m_spinTcpAck->setRange(0, 2147483647);
    m_spinTcpAck->setValue(0);
    m_spinTcpAck->setMaximumWidth(70);
    tcpPortRow->addWidget(m_spinTcpSrcPort);
    tcpPortRow->addWidget(new QLabel("→", pageTcp));
    tcpPortRow->addWidget(m_spinTcpDstPort);
    tcpPortRow->addWidget(new QLabel("Seq:", pageTcp));
    tcpPortRow->addWidget(m_spinTcpSeq);
    tcpPortRow->addWidget(new QLabel("Ack:", pageTcp));
    tcpPortRow->addWidget(m_spinTcpAck);
    tcpPortRow->addStretch();

    QLabel *lblTcpFlags = new QLabel("TCP 标志位:", pageTcp);
    lblTcpFlags->setFixedWidth(110);
    lblTcpFlags->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    QHBoxLayout *tcpFlagRow = new QHBoxLayout();
    tcpFlagRow->setSpacing(8);
    m_chkTcpSyn = new QCheckBox("SYN", pageTcp); m_chkTcpSyn->setChecked(true);
    m_chkTcpAck = new QCheckBox("ACK", pageTcp);
    m_chkTcpPsh = new QCheckBox("PSH", pageTcp);
    m_chkTcpFin = new QCheckBox("FIN", pageTcp);
    m_chkTcpRst = new QCheckBox("RST", pageTcp);
    tcpFlagRow->addWidget(m_chkTcpSyn);
    tcpFlagRow->addWidget(m_chkTcpAck);
    tcpFlagRow->addWidget(m_chkTcpPsh);
    tcpFlagRow->addWidget(m_chkTcpFin);
    tcpFlagRow->addWidget(m_chkTcpRst);
    tcpFlagRow->addStretch();

    tcpGrid->addWidget(lblTcpSrcIp, 0, 0);
    tcpGrid->addWidget(m_editTcpSrcIp, 0, 1);
    tcpGrid->addWidget(lblTcpDstIp, 0, 2);
    tcpGrid->addWidget(m_editTcpDstIp, 0, 3);
    tcpGrid->addWidget(lblTcpPorts, 1, 0);
    tcpGrid->addLayout(tcpPortRow, 1, 1, 1, 3);
    tcpGrid->addWidget(lblTcpFlags, 2, 0);
    tcpGrid->addLayout(tcpFlagRow, 2, 1, 1, 3);
    m_txProtoStack->addWidget(pageTcp);

    // Page 3: ARP
    QWidget *pageArp = new QWidget(m_txProtoStack);
    QGridLayout *arpGrid = new QGridLayout(pageArp);
    arpGrid->setContentsMargins(0, 4, 0, 2);
    arpGrid->setHorizontalSpacing(6);
    arpGrid->setVerticalSpacing(6);

    QLabel *lblArpOp = new QLabel("ARP 操作:", pageArp);
    lblArpOp->setFixedWidth(110);
    lblArpOp->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_comboArpOp = new QComboBox(pageArp);
    m_comboArpOp->setItemDelegate(new QStyledItemDelegate(m_comboArpOp));
    m_comboArpOp->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_comboArpOp->setMinimumContentsLength(8);
    m_comboArpOp->addItem("1 - ARP Request", 1);
    m_comboArpOp->addItem("2 - ARP Reply", 2);

    QLabel *lblArpTMac = new QLabel("目标 MAC:", pageArp);
    lblArpTMac->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_editArpTargetMac = new QLineEdit("00:00:00:00:00:00", pageArp);
    m_editArpTargetMac->setMinimumWidth(60);

    QLabel *lblArpSIp = new QLabel("发送端 IP:", pageArp);
    lblArpSIp->setFixedWidth(110);
    lblArpSIp->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_editArpSenderIp = new QLineEdit("192.168.1.100", pageArp);
    m_editArpSenderIp->setMinimumWidth(60);

    QLabel *lblArpTIp = new QLabel("目标 IP:", pageArp);
    lblArpTIp->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_editArpTargetIp = new QLineEdit("192.168.1.1", pageArp);
    m_editArpTargetIp->setMinimumWidth(60);

    arpGrid->addWidget(lblArpOp, 0, 0);
    arpGrid->addWidget(m_comboArpOp, 0, 1);
    arpGrid->addWidget(lblArpTMac, 0, 2);
    arpGrid->addWidget(m_editArpTargetMac, 0, 3);
    arpGrid->addWidget(lblArpSIp, 1, 0);
    arpGrid->addWidget(m_editArpSenderIp, 1, 1);
    arpGrid->addWidget(lblArpTIp, 1, 2);
    arpGrid->addWidget(m_editArpTargetIp, 1, 3);
    m_txProtoStack->addWidget(pageArp);

    m_txProtoStack->setVisible(false);
    grpLayout->addWidget(m_txProtoStack);

    // 2. Payload Header & Mode Bar
    QHBoxLayout *payloadHeadLayout = new QHBoxLayout();
    m_lblPayload = new QLabel("载荷数据 (Payload):", grpTx);
    m_radioHexPayload = new QRadioButton("HEX 模式", grpTx);
    m_radioAsciiPayload = new QRadioButton("ASCII 文本", grpTx);
    m_radioHexPayload->setChecked(true);
    connect(m_radioAsciiPayload, &QRadioButton::toggled, this, &MainWindow::onPayloadModeChanged);

    m_btnLoadDat = new QPushButton(" 加载文件", grpTx);
    m_btnLoadDat->setIcon(QIcon(":/resources/icons/export.svg"));
    m_btnLoadDat->setObjectName("btnActionSecondary");
    m_btnLoadDat->setMinimumWidth(112);
    m_btnLoadDat->setToolTip("选择外部 .dat / .bin / .hex 数据文件作为发送载荷");
    connect(m_btnLoadDat, &QPushButton::clicked, this, &MainWindow::onLoadDatFile);

    payloadHeadLayout->addWidget(m_lblPayload);
    payloadHeadLayout->addWidget(m_radioHexPayload);
    payloadHeadLayout->addWidget(m_radioAsciiPayload);
    payloadHeadLayout->addStretch();
    payloadHeadLayout->addWidget(m_btnLoadDat);
    grpLayout->addLayout(payloadHeadLayout);

    // .dat file status & control bar (compact and never squeezes right panel)
    m_datBanner = new QWidget(grpTx);
    QHBoxLayout *datBannerLayout = new QHBoxLayout(m_datBanner);
    datBannerLayout->setContentsMargins(6, 4, 6, 4);
    datBannerLayout->setSpacing(8);

    m_lblDatTag = new QLabel("📦 文件发送模式:", m_datBanner);

    m_chkDatFragment = new QCheckBox("分片发送", m_datBanner);
    m_chkDatFragment->setChecked(true);
    m_chkDatFragment->setToolTip("勾选后将文件按指定单帧大小分片发送；未勾选则单帧整体发送");
    connect(m_chkDatFragment, &QCheckBox::toggled, this, [this](bool) {
        if (!m_datFileData.isEmpty()) updateDatFileInfoDisplay();
    });

    m_spinDatChunkSize = new QSpinBox(m_datBanner);
    m_spinDatChunkSize->setRange(46, 9000);
    m_spinDatChunkSize->setValue(1460);
    m_spinDatChunkSize->setSuffix(" B/帧");
    m_spinDatChunkSize->setFixedWidth(92);
    m_spinDatChunkSize->setToolTip("设置文件分片时每帧的有效载荷大小（标准以太网帧建议 ≤1460 字节，巨型帧可设为 3000 或更大）");
    connect(m_spinDatChunkSize, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) {
        if (!m_datFileData.isEmpty()) updateDatFileInfoDisplay();
    });

    m_btnClearDat = new QPushButton(" ✕ 取消文件", m_datBanner);
    m_btnClearDat->setObjectName("btnSmallAction");
    m_btnClearDat->setMinimumWidth(86);
    m_btnClearDat->setToolTip("退出文件发送模式，恢复手动输入 Hex/ASCII 数据");
    connect(m_btnClearDat, &QPushButton::clicked, this, &MainWindow::onClearDatFile);

    datBannerLayout->addWidget(m_lblDatTag);
    datBannerLayout->addStretch();
    datBannerLayout->addWidget(m_chkDatFragment);
    datBannerLayout->addWidget(m_spinDatChunkSize);
    datBannerLayout->addWidget(m_btnClearDat);
    grpLayout->addWidget(m_datBanner);
    m_datBanner->setVisible(false);

    // Payload Text Edit
    m_editPayload = new QPlainTextEdit(grpTx);
    m_editPayload->setPlaceholderText("请输入载荷数据 (HEX 模式支持空格或连续字符，如: 01 02 03 04 55 AA BB CC ...)");
    m_editPayload->setPlainText("00 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F\n10 11 12 13 14 15 16 17 18 19 1A 1B 1C 1D 1E 1F");
    m_editPayload->setMinimumHeight(110);
    connect(m_editPayload, &QPlainTextEdit::textChanged, this, [this]() {
        if (m_radioAsciiPayload && m_radioAsciiPayload->isChecked()) {
            m_asciiEditedByUser = true;
        }
    });
    grpLayout->addWidget(m_editPayload, 1);

    // Fast generation toolbar
    QHBoxLayout *fastFillLayout = new QHBoxLayout();
    m_btnGenCounter = new QPushButton(" 递增序号", grpTx);
    m_btnGenCounter->setIcon(QIcon(":/resources/icons/counter.svg"));
    m_btnGenRandom = new QPushButton(" 随机 64B", grpTx);
    m_btnGenRandom->setIcon(QIcon(":/resources/icons/random.svg"));
    m_btnClearPayload = new QPushButton(" 清空", grpTx);
    m_btnClearPayload->setIcon(QIcon(":/resources/icons/clean.svg"));
    connect(m_btnGenCounter, &QPushButton::clicked, this, &MainWindow::onGeneratePayloadCounter);
    connect(m_btnGenRandom, &QPushButton::clicked, this, &MainWindow::onGeneratePayloadRandom);
    connect(m_btnClearPayload, &QPushButton::clicked, this, [this]() {
        if (!m_datFileData.isEmpty()) {
            onClearDatFile();
        }
        m_editPayload->clear();
    });

    m_chkPadTo60 = new QCheckBox("自动补齐至 60/64 字节 (最小帧长)", grpTx);
    m_chkPadTo60->setChecked(true);

    fastFillLayout->addWidget(m_btnGenCounter);
    fastFillLayout->addWidget(m_btnGenRandom);
    fastFillLayout->addWidget(m_btnClearPayload);
    fastFillLayout->addStretch();
    fastFillLayout->addWidget(m_chkPadTo60);
    grpLayout->addLayout(fastFillLayout);

    // 3. Send Control & Loop
    QGroupBox *grpSendCtrl = new QGroupBox(grpTx);
    QVBoxLayout *sendCtrlLayout = new QVBoxLayout(grpSendCtrl);
    sendCtrlLayout->setSpacing(6);

    QHBoxLayout *loopLayout = new QHBoxLayout();
    m_chkLoopSend = new QCheckBox("定时循环发送", grpSendCtrl);
    connect(m_chkLoopSend, &QCheckBox::toggled, this, &MainWindow::onLoopSendToggled);

    m_lblInterval = new QLabel("间隔 (ms):", grpSendCtrl);
    m_spinInterval = new QSpinBox(grpSendCtrl);
    m_spinInterval->setRange(1, 60000);
    m_spinInterval->setValue(100);

    m_lblLoopCount = new QLabel("发送次数 (0=无限):", grpSendCtrl);
    m_spinLoopCount = new QSpinBox(grpSendCtrl);
    m_spinLoopCount->setRange(0, 1000000);
    m_spinLoopCount->setValue(0);

    loopLayout->addWidget(m_chkLoopSend);
    loopLayout->addWidget(m_lblInterval);
    loopLayout->addWidget(m_spinInterval);
    loopLayout->addWidget(m_lblLoopCount);
    loopLayout->addWidget(m_spinLoopCount);
    loopLayout->addStretch();
    sendCtrlLayout->addLayout(loopLayout);

    QHBoxLayout *btnSendLayout = new QHBoxLayout();
    btnSendLayout->setSpacing(8);
    m_btnSend = new QPushButton(" 发送", grpSendCtrl);
    m_btnSend->setObjectName("btnSend");
    m_btnSend->setIcon(QIcon(":/resources/icons/send.svg"));
    m_btnSend->setIconSize(QSize(16, 16));
    m_btnSend->setMinimumWidth(100);
    connect(m_btnSend, &QPushButton::clicked, this, &MainWindow::onSendSinglePacket);

    m_btnResetTxCount = new QPushButton(" 计数清零", grpSendCtrl);
    m_btnResetTxCount->setObjectName("btnResetTxCount");
    m_btnResetTxCount->setIcon(QIcon(":/resources/icons/clean.svg"));
    m_btnResetTxCount->setIconSize(QSize(14, 14));
    m_btnResetTxCount->setMinimumWidth(95);
    m_btnResetTxCount->setToolTip("清零已发送报文总帧数、总字节数以及循环发送计数");
    connect(m_btnResetTxCount, &QPushButton::clicked, this, &MainWindow::onResetTxCount);

    btnSendLayout->addWidget(m_btnSend);
    btnSendLayout->addWidget(m_btnResetTxCount);
    btnSendLayout->addStretch();
    sendCtrlLayout->addLayout(btnSendLayout);

    m_lblTxStatus = new QLabel(grpSendCtrl);
    m_lblTxStatus->setWordWrap(true);
    m_lblTxStatus->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_lblTxStatus->setMinimumWidth(0);
    setTxStatus("就绪 (共发: 0 帧)", "", "#94a3b8");
    sendCtrlLayout->addWidget(m_lblTxStatus);

    grpLayout->addWidget(grpSendCtrl);
    mainLayout->addWidget(grpTx, 1);
}

void MainWindow::setupRxPanel(QWidget *parent)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(parent);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    QGroupBox *grpRx = new QGroupBox(parent);
    QVBoxLayout *grpLayout = new QVBoxLayout(grpRx);
    grpLayout->setContentsMargins(10, 8, 10, 8);
    grpLayout->setSpacing(6);

    // Top Filter Header: Left is dynamic filter rows, Right is MaxRows + AutoScroll + Clear
    QHBoxLayout *filterHeaderLayout = new QHBoxLayout();
    filterHeaderLayout->setSpacing(8);

    m_filterRowsLayout = new QVBoxLayout();
    m_filterRowsLayout->setSpacing(4);
    m_filterRowsLayout->setContentsMargins(0, 0, 0, 0);

    // Right action controls (fixed at top-right)
    QWidget *rightControlsWidget = new QWidget(grpRx);
    QHBoxLayout *rightControlsLayout = new QHBoxLayout(rightControlsWidget);
    rightControlsLayout->setContentsMargins(0, 0, 0, 0);
    rightControlsLayout->setSpacing(6);

    m_lblMaxRows = new QLabel("上限:", rightControlsWidget);
    m_lblMaxRows->setToolTip("界面表格最大保留帧数（超出自动环形淘汰，防止内存无限增长）");
    m_spinMaxDisplayRows = new QSpinBox(rightControlsWidget);
    m_spinMaxDisplayRows->setRange(1000, 500000);
    m_spinMaxDisplayRows->setSingleStep(5000);
    m_spinMaxDisplayRows->setValue(20000);
    m_spinMaxDisplayRows->setSuffix(" 帧");
    m_spinMaxDisplayRows->setMinimumWidth(104);
    m_spinMaxDisplayRows->setToolTip("界面表格最大保留帧数（默认 20000 帧，超出自动剔除最旧数据）");

    m_chkAutoScroll = new QCheckBox("自动滚屏", rightControlsWidget);
    m_chkAutoScroll->setChecked(true);

    m_btnClearRx = new QPushButton(" 清空", rightControlsWidget);
    m_btnClearRx->setIcon(QIcon(":/resources/icons/clear.svg"));
    m_btnClearRx->setIconSize(QSize(14, 14));
    m_btnClearRx->setMinimumWidth(78);
    m_btnClearRx->setToolTip("清空当前接收数据列表、协议树及十六进制视图");
    connect(m_btnClearRx, &QPushButton::clicked, this, &MainWindow::onClearPackets);

    rightControlsLayout->addWidget(m_lblMaxRows);
    rightControlsLayout->addWidget(m_spinMaxDisplayRows);
    rightControlsLayout->addWidget(m_chkAutoScroll);
    rightControlsLayout->addWidget(m_btnClearRx);

    filterHeaderLayout->addLayout(m_filterRowsLayout, 1);
    filterHeaderLayout->addWidget(rightControlsWidget, 0, Qt::AlignTop);
    grpLayout->addLayout(filterHeaderLayout);

    // Table Widget
    m_tablePackets = new QTableWidget(grpRx);
    m_tablePackets->setColumnCount(7);
    m_tablePackets->setHorizontalHeaderLabels({
        "序号", "时间戳", "源 MAC 地址", "目的 MAC 地址", "协议", "长度", "信息摘要 (Info)"
    });
    m_tablePackets->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tablePackets->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tablePackets->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tablePackets->verticalHeader()->setVisible(false);
    m_tablePackets->verticalHeader()->setDefaultSectionSize(24);
    m_tablePackets->setAlternatingRowColors(true);
    m_tablePackets->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_tablePackets->setTextElideMode(Qt::ElideRight);
    m_tablePackets->setShowGrid(true);

    m_tablePackets->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Interactive);
    m_tablePackets->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);
    m_tablePackets->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
    m_tablePackets->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Interactive);
    m_tablePackets->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Interactive);
    m_tablePackets->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Interactive);
    m_tablePackets->horizontalHeader()->setSectionResizeMode(6, QHeaderView::Stretch);
    m_tablePackets->horizontalHeader()->setStretchLastSection(true);
    m_tablePackets->horizontalHeader()->setHighlightSections(false);

    m_tablePackets->setColumnWidth(0, 38);   // 序号
    m_tablePackets->setColumnWidth(1, 85);   // 时间戳 (hh:mm:ss.zzz)
    m_tablePackets->setColumnWidth(2, 116);  // 源 MAC 地址 (AA:BB:CC:DD:EE:FF)
    m_tablePackets->setColumnWidth(3, 116);  // 目的 MAC 地址 (AA:BB:CC:DD:EE:FF)
    m_tablePackets->setColumnWidth(4, 110);  // 以太网类型 (0x88B5 (FPGA实验1))
    m_tablePackets->setColumnWidth(5, 42);   // 长度 (Byte)

    connect(m_tablePackets, &QTableWidget::itemSelectionChanged, this, &MainWindow::onPacketTableSelectionChanged);

    // Right-Click Context Menu for Quick Filtering and Copying
    m_tablePackets->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_tablePackets, &QTableWidget::customContextMenuRequested, this, [this](const QPoint &pos) {
        int row = m_tablePackets->rowAt(pos.y());
        if (row < 0 || row >= m_tablePackets->rowCount()) return;

        QTableWidgetItem *itemIdx = m_tablePackets->item(row, 0);
        if (!itemIdx) return;
        int frameIdx = itemIdx->text().toInt();

        EthernetFrame selectedFrame;
        for (const EthernetFrame &f : m_allFrames) {
            if (f.index == frameIdx) {
                selectedFrame = f;
                break;
            }
        }
        if (!selectedFrame.isValid) return;

        QMenu menu(this);
        QAction *actFilterSrcMac = menu.addAction(QString("🔍 以此源 MAC 过滤 (%1)").arg(selectedFrame.srcMac));
        QAction *actFilterDstMac = menu.addAction(QString("🔍 以此目的 MAC 过滤 (%1)").arg(selectedFrame.dstMac));
        QAction *actFilterType = menu.addAction(QString("🔍 以此协议类型过滤 (%1)").arg(selectedFrame.etherTypeDesc));
        if (!selectedFrame.srcIp.isEmpty()) {
            menu.addSeparator();
            QAction *actFilterSrcIp = menu.addAction(QString("🔍 以此源 IP 过滤 (%1)").arg(selectedFrame.srcIp));
            connect(actFilterSrcIp, &QAction::triggered, this, [this, selectedFrame]() {
                setOrAddFilter(3, selectedFrame.srcIp); // 仅源 IP
            });
        }
        menu.addSeparator();
        QAction *actCopyMac = menu.addAction("📋 复制源 MAC 地址");
        QAction *actCopyPayload = menu.addAction("📋 复制有效载荷 (Hex)");

        connect(actFilterSrcMac, &QAction::triggered, this, [this, selectedFrame]() {
            setOrAddFilter(1, selectedFrame.srcMac); // 仅源 MAC
        });
        connect(actFilterDstMac, &QAction::triggered, this, [this, selectedFrame]() {
            setOrAddFilter(2, selectedFrame.dstMac); // 仅目的 MAC
        });
        connect(actFilterType, &QAction::triggered, this, [this, selectedFrame]() {
            setOrAddFilter(5, QString("0x%1").arg(selectedFrame.etherType, 4, 16, QChar('0'))); // 仅以太网类型
        });
        connect(actCopyMac, &QAction::triggered, this, [selectedFrame]() {
            QApplication::clipboard()->setText(selectedFrame.srcMac);
        });
        connect(actCopyPayload, &QAction::triggered, this, [selectedFrame]() {
            QApplication::clipboard()->setText(selectedFrame.payload.toHex(' ').toUpper());
        });

        menu.exec(m_tablePackets->viewport()->mapToGlobal(pos));
    });

    grpLayout->addWidget(m_tablePackets);

    // Filter info label
    m_lblFilterInfo = new QLabel("当前显示: 0 / 0 帧", grpRx);
    m_lblFilterInfo->setStyleSheet("color: #64748b; font-size: 11px;");
    grpLayout->addWidget(m_lblFilterInfo);

    // Initialize the default 1st filter row after table and label are created
    addFilterRow(0, "");

    mainLayout->addWidget(grpRx);
}

void MainWindow::setupTreePanel(QWidget *parent)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(parent);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    QGroupBox *grpTree = new QGroupBox(parent);
    QVBoxLayout *treeLayout = new QVBoxLayout(grpTree);
    treeLayout->setContentsMargins(6, 6, 6, 6);
    m_treeDetails = new QTreeWidget(grpTree);
    m_treeDetails->setHeaderLabels({"协议字段 / 名称", "解析数值与描述"});
    m_treeDetails->header()->setSectionResizeMode(0, QHeaderView::Interactive);
    m_treeDetails->setColumnWidth(0, 230);
    m_treeDetails->header()->setSectionResizeMode(1, QHeaderView::Stretch);
    connect(m_treeDetails, &QTreeWidget::itemClicked, this, &MainWindow::onDetailTreeItemClicked);
    treeLayout->addWidget(m_treeDetails);

    mainLayout->addWidget(grpTree);
}

void MainWindow::setupHexPanel(QWidget *parent)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(parent);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    QGroupBox *grpHex = new QGroupBox(parent);
    QVBoxLayout *hexLayout = new QVBoxLayout(grpHex);
    hexLayout->setContentsMargins(6, 6, 6, 6);
    m_hexViewer = new HexViewer(grpHex);
    hexLayout->addWidget(m_hexViewer);

    mainLayout->addWidget(grpHex);
}


void MainWindow::setupStatusBar()
{
    m_statusDriver = new QLabel(" 驱动状态: 正在初始化...", this);
    m_statusRxStats = new QLabel("Rx: 0 帧 / 0.0 KB", this);
    m_statusTxStats = new QLabel("Tx: 0 帧 / 0.0 KB", this);
    m_statusLiveLog = new QLabel("💾 实时存盘: 未开启", this);
    m_statusRate = new QLabel("Rx速率: 0.0 KB/s (0 pps)", this);

    m_statusDriver->setStyleSheet("color: #60a5fa; font-weight: bold; margin-right: 20px;");
    m_statusRxStats->setStyleSheet("color: #34d399; font-weight: 500; margin-right: 20px;");
    m_statusTxStats->setStyleSheet("color: #fbbf24; font-weight: 500; margin-right: 20px;");
    m_statusLiveLog->setStyleSheet("color: #94a3b8; font-weight: 500; margin-right: 20px;");
    m_statusRate->setStyleSheet("color: #f1f5f9; font-weight: 600;");

    statusBar()->addWidget(m_statusDriver);
    statusBar()->addWidget(m_statusRxStats);
    statusBar()->addWidget(m_statusTxStats);
    statusBar()->addWidget(m_statusLiveLog);
    statusBar()->addWidget(m_statusRate);
}


void MainWindow::onRefreshInterfaces()
{
    m_comboAdapters->clear();
    m_interfaces = m_driver->getInterfaces();

    if (!m_driver->isDriverLoaded()) {
        m_statusDriver->setText(trUi("驱动状态: Npcap 驱动未找到！", "Driver: Npcap not found!"));
        m_statusDriver->setStyleSheet("color: #ea4a0f; font-weight: bold;");
        QMessageBox msgBox(this);
        msgBox.setIcon(QMessageBox::Warning);
        msgBox.setWindowTitle(trUi("Npcap 驱动缺失", "Npcap Driver Missing"));
        msgBox.setText(trUi(
            "未检测到 Npcap / WinPcap 底层抓包驱动，无法进行 MAC 层数据捕获与发送。\n\n"
            "请前往 Npcap 官网免费下载安装（安装时建议勾选 WinPcap API-compatible Mode），安装完成后点击「刷新」即可。",
            "Npcap / WinPcap driver was not detected. MAC-layer packet capture and transmission require Npcap.\n\n"
            "Please download and install Npcap from the official website (check 'WinPcap API-compatible Mode'), then click Refresh."));
        msgBox.setDetailedText(m_driver->driverError());
        QPushButton *btnDownload = msgBox.addButton(trUi("前往官网下载 Npcap", "Download Npcap"), QMessageBox::AcceptRole);
        msgBox.addButton(trUi("稍后再说", "Later"), QMessageBox::RejectRole);
        msgBox.exec();
        if (msgBox.clickedButton() == btnDownload) {
            QDesktopServices::openUrl(QUrl("https://npcap.com/#download"));
        }
        return;
    }

    m_statusDriver->setText(trUi(
        QString("驱动状态: Npcap 正常 (发现 %1 个可用网卡)").arg(m_interfaces.size()),
        QString("Driver: Npcap Ready (%1 interfaces)").arg(m_interfaces.size())));
    m_statusDriver->setStyleSheet(QString("color: %1; font-weight: bold; margin-right: 20px;").arg(m_palette.statusDriverFg));

    int bestIndex = 0;
    int bestScore = -100;

    for (int i = 0; i < m_interfaces.size(); ++i) {
        const NetInterfaceInfo &info = m_interfaces[i];
        QString nameDisp = info.friendlyName.isEmpty() ? info.name : info.friendlyName;
        QString shownName = nameDisp;
        if (m_lang == AppLang::EnUS) {
            shownName.replace("以太网", "Ethernet");
            shownName.replace("本地连接", "Local Area Connection");
        }

        QString mtuStr;
        if (info.mtu > 1500) {
            mtuStr = trUi(QString("[MTU: %1 巨型帧]").arg(info.mtu), QString("[MTU: %1 Jumbo]").arg(info.mtu));
        } else if (info.mtu > 0) {
            mtuStr = QString("[MTU: %1]").arg(info.mtu);
        }

        QString text = QString("[%1] %2 (%3) %4 - MAC: %5")
                           .arg(i + 1)
                           .arg(shownName)
                           .arg(info.ipAddress.isEmpty() ? trUi("未配置IP", "No IP") : info.ipAddress)
                           .arg(mtuStr)
                           .arg(info.macAddress.isEmpty() ? trUi("未知MAC", "Unknown MAC") : info.macAddress);
        text = text.simplified();
        m_comboAdapters->addItem(text, info.name);

        // Smart score to pick default Ethernet card:
        int score = 0;
        if (!info.isLoopback && !nameDisp.contains("Loopback", Qt::CaseInsensitive)) score += 10;
        if (!info.ipAddress.isEmpty() && info.ipAddress != "127.0.0.1") score += 50;
        if (info.mtu > 1500) score += 30; // Prioritize Jumbo Frame configured NIC
        if (nameDisp.contains("以太网", Qt::CaseInsensitive) || nameDisp.contains("Ethernet", Qt::CaseInsensitive) ||
            nameDisp.contains("PCIe", Qt::CaseInsensitive) || nameDisp.contains("Realtek", Qt::CaseInsensitive) ||
            nameDisp.contains("Intel", Qt::CaseInsensitive) || nameDisp.contains("GbE", Qt::CaseInsensitive)) score += 20;
        if (nameDisp.contains("WLAN", Qt::CaseInsensitive) || nameDisp.contains("Wi-Fi", Qt::CaseInsensitive) || nameDisp.contains("Wireless", Qt::CaseInsensitive)) score -= 15;
        if (nameDisp.contains("Virtual", Qt::CaseInsensitive) || nameDisp.contains("VMware", Qt::CaseInsensitive) || nameDisp.contains("VirtualBox", Qt::CaseInsensitive) || nameDisp.contains("vEthernet", Qt::CaseInsensitive)) score -= 20;
        if (nameDisp.contains("Bluetooth", Qt::CaseInsensitive)) score -= 30;

        if (score > bestScore) {
            bestScore = score;
            bestIndex = i;
        }
    }

    if (!m_interfaces.isEmpty()) {
        m_comboAdapters->setCurrentIndex(bestIndex);
        onInterfaceSelectionChanged(bestIndex);
    }
}

void MainWindow::onInterfaceSelectionChanged(int index)
{
    if (index >= 0 && index < m_interfaces.size()) {
        const NetInterfaceInfo &info = m_interfaces[index];
        if (!info.macAddress.isEmpty()) {
            m_editSrcMac->setText(info.macAddress);
        }
        if (!info.ipAddress.isEmpty()) {
            if (m_editUdpSrcIp) m_editUdpSrcIp->setText(info.ipAddress);
            if (m_editTcpSrcIp) m_editTcpSrcIp->setText(info.ipAddress);
            if (m_editArpSenderIp) m_editArpSenderIp->setText(info.ipAddress);
        }
        QString nameDisp = info.friendlyName.isEmpty() ? info.name : info.friendlyName;
        QString mtuDesc = info.mtu > 1500 ? QString(" (MTU %1 巨型帧支持)").arg(info.mtu) : (info.mtu > 0 ? QString(" (MTU %1 标准帧)").arg(info.mtu) : "");
        statusBar()->showMessage(QString("当前选中网卡: %1%2").arg(nameDisp).arg(mtuDesc), 3000);
    }
}

void MainWindow::onStartStopCapture()
{
    if (m_driver->isCapturing()) {
        m_driver->closeDevice();
        m_btnStartStop->setText(" 启动监听");
        m_btnStartStop->setIcon(QIcon(":/resources/icons/start.svg"));
        m_btnStartStop->setObjectName("btnStart");
        m_btnStartStop->setStyle(m_btnStartStop->style());
        m_comboAdapters->setEnabled(true);
        m_btnRefresh->setEnabled(true);
        m_chkPromisc->setEnabled(true);
        m_statusDriver->setText(" 状态: 监听已停止");
    } else {
        int idx = m_comboAdapters->currentIndex();
        if (idx < 0 || idx >= m_interfaces.size()) {
            QMessageBox::warning(this, "警告", "请先选择一个有效的网卡！");
            return;
        }

        QString devName = m_interfaces[idx].name;
        bool promisc = m_chkPromisc->isChecked();

        if (m_driver->openDevice(devName, promisc)) {
            m_btnStartStop->setText(" 停止监听");
            m_btnStartStop->setIcon(QIcon(":/resources/icons/stop.svg"));
            m_btnStartStop->setObjectName("btnStop");
            m_btnStartStop->setStyle(m_btnStartStop->style());
            m_comboAdapters->setEnabled(false);
            m_btnRefresh->setEnabled(false);
            m_chkPromisc->setEnabled(false);
            m_statusDriver->setText(QString(" 状态: 正在监听 %1").arg(m_interfaces[idx].friendlyName));
        } else {
            QMessageBox::critical(this, "错误", "无法打开网卡！请以管理员权限运行程序，或检查网卡是否被占用。");
        }
    }
}


void MainWindow::onClearPackets()
{
    QMutexLocker locker(&m_frameMutex);
    m_allFrames.clear();
    m_pendingFrames.clear();
    m_tablePackets->setRowCount(0);
    m_treeDetails->clear();
    m_hexViewer->clear();
    m_totalRxPackets = 0;
    m_totalRxBytes = 0;
    m_lblFilterInfo->setText("当前显示: 0 / 0 帧");
}

QList<EthernetFrame> MainWindow::getFilteredFrames() const
{
    QList<EthernetFrame> filtered;
    for (const EthernetFrame &frame : m_allFrames) {
        if (const_cast<MainWindow*>(this)->applyFilter(frame)) {
            filtered.append(frame);
        }
    }
    return filtered;
}

void MainWindow::onSavePcap()
{
    QList<EthernetFrame> framesToSave = getFilteredFrames();
    if (framesToSave.isEmpty()) {
        QMessageBox::information(this, "提示", "当前过滤规则下没有匹配的数据包可保存。");
        return;
    }

    QString defaultName = QString("capture_filtered_%1.pcap").arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss"));
    QString filePath = QFileDialog::getSaveFileName(this, "保存过滤后的 PCAP 抓包文件", defaultName, "Wireshark PCAP Files (*.pcap)");
    if (filePath.isEmpty()) return;

    QString error;
    if (PcapWriter::saveToPcapFile(filePath, framesToSave, &error)) {
        QMessageBox::information(
            this,
            "保存成功",
            QString("已成功保存 %1 个过滤后的数据包（共捕获 %2 个）至:\n%3\n可以直接使用 Wireshark 打开！")
                .arg(framesToSave.size())
                .arg(m_allFrames.size())
                .arg(filePath)
        );
    } else {
        QMessageBox::critical(this, "保存失败", QString("保存 PCAP 文件失败:\n%1").arg(error));
    }
}

void MainWindow::onSavePayload()
{
    QList<EthernetFrame> framesToSave = getFilteredFrames();
    if (framesToSave.isEmpty()) {
        QMessageBox::information(this, "提示", "当前过滤规则下没有匹配的数据包，无法提取有效载荷。");
        return;
    }

    QString defaultName = QString("payload_filtered_%1.dat").arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss"));
    QString selectedFilter;
    QString filePath = QFileDialog::getSaveFileName(
        this,
        "保存过滤后的有效数据载荷 (去除 MAC 帧头)",
        defaultName,
        "纯二进制数据文件 (*.dat *.bin);;十六进制格式化文本 (*.txt *.hex)",
        &selectedFilter
    );
    if (filePath.isEmpty()) return;

    bool rawBinary = !filePath.endsWith(".txt", Qt::CaseInsensitive) && !filePath.endsWith(".hex", Qt::CaseInsensitive);

    QString error;
    if (PcapWriter::savePayloadToFile(filePath, framesToSave, rawBinary, &error)) {
        qint64 totalBytes = 0;
        int validPackets = 0;
        for (const EthernetFrame &f : framesToSave) {
            if (f.isValid && !f.payload.isEmpty()) {
                totalBytes += f.payload.size();
                validPackets++;
            }
        }
        QMessageBox::information(
            this,
            "保存成功",
            QString("已成功提取并保存 %1 个过滤报文的有效载荷（已剥除 MAC 帧头）：\n"
                    "• 载荷总大小: %2 字节 (%3 KB)\n"
                    "• 过滤报文数: %4 / %5 (总捕获)\n"
                    "• 保存格式: %6\n"
                    "• 文件路径: %7")
                .arg(validPackets)
                .arg(totalBytes)
                .arg(QString::number(totalBytes / 1024.0, 'f', 2))
                .arg(framesToSave.size())
                .arg(m_allFrames.size())
                .arg(rawBinary ? "纯二进制 (.dat/.bin)" : "十六进制文本 (.txt/.hex)")
                .arg(filePath)
        );
    } else {
        QMessageBox::critical(this, "保存失败", QString("保存载荷数据失败:\n%1").arg(error));
    }
}

void MainWindow::onExportCsv()
{
    QList<EthernetFrame> framesToSave = getFilteredFrames();
    if (framesToSave.isEmpty()) {
        QMessageBox::information(this, "提示", "当前过滤规则下没有匹配的数据包，无法导出。");
        return;
    }

    QString defaultName = QString("mac_frames_filtered_%1.csv").arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss"));
    QString filePath = QFileDialog::getSaveFileName(this, "导出过滤后的 CSV 表格", defaultName, "CSV Files (*.csv)");
    if (filePath.isEmpty()) return;

    QString error;
    if (PcapWriter::saveToCsvFile(filePath, framesToSave, &error)) {
        QMessageBox::information(
            this,
            "导出成功",
            QString("已成功导出 %1 条过滤记录（共捕获 %2 条）至:\n%3")
                .arg(framesToSave.size())
                .arg(m_allFrames.size())
                .arg(filePath)
        );
    } else {
        QMessageBox::critical(this, "导出失败", QString("导出 CSV 文件失败:\n%1").arg(error));
    }
}

void MainWindow::onFrameReceived(const QByteArray &data, qint64 sec, qint64 usec)
{
    QMutexLocker locker(&m_frameMutex);
    int nextIdx = m_allFrames.size() + m_pendingFrames.size() + 1;
    EthernetFrame frame = EthernetFrame::parse(data, sec, usec, nextIdx);

    // Live Stream Logging (Asynchronous Zero-Packet-Loss)
    if (m_streamLogger && m_streamLogger->isLogging()) {
        if (applyFilter(frame)) {
            m_streamLogger->enqueueFrame(frame);
        }
    }

    m_pendingFrames.append(frame);
    m_totalRxPackets++;
    m_totalRxBytes += data.size();
}

void MainWindow::onDriverStatus(const QString &msg)
{
    statusBar()->showMessage(msg, 3000);
}

void MainWindow::onBatchUiUpdate()
{
    QList<EthernetFrame> batch;
    {
        QMutexLocker locker(&m_frameMutex);
        if (m_pendingFrames.isEmpty()) {
            if (m_streamLogger && m_streamLogger->isLogging()) {
                quint64 p = 0, b = 0;
                m_streamLogger->getStats(p, b);
                if (m_statusLiveLog) {
                    m_statusLiveLog->setText(QString("💾 实时已存: %1 帧 (%2 MB)")
                                                .arg(p)
                                                .arg(b / (1024.0 * 1024.0), 0, 'f', 2));
                    m_statusLiveLog->setStyleSheet("color: #34d399; font-weight: bold; margin-right: 20px;");
                }
            }
            return;
        }
        batch = m_pendingFrames;
        m_pendingFrames.clear();

        m_allFrames.append(batch);

        // Circular buffer protection on memory storage
        int maxCap = m_spinMaxDisplayRows ? m_spinMaxDisplayRows->value() : 20000;
        if (m_allFrames.size() > maxCap * 2) {
            int toRemove = m_allFrames.size() - maxCap;
            m_allFrames.erase(m_allFrames.begin(), m_allFrames.begin() + toRemove);
        }
    }

    if (m_streamLogger && m_streamLogger->isLogging()) {
        quint64 p = 0, b = 0;
        m_streamLogger->getStats(p, b);
        if (m_statusLiveLog) {
            m_statusLiveLog->setText(QString("💾 实时已存: %1 帧 (%2 MB)")
                                        .arg(p)
                                        .arg(b / (1024.0 * 1024.0), 0, 'f', 2));
            m_statusLiveLog->setStyleSheet("color: #34d399; font-weight: bold; margin-right: 20px;");
        }
    }

    m_tablePackets->setUpdatesEnabled(false);

    int maxDisplayRows = m_spinMaxDisplayRows ? m_spinMaxDisplayRows->value() : 20000;

    for (const EthernetFrame &frame : batch) {
        if (!applyFilter(frame)) {
            continue;
        }

        int row = m_tablePackets->rowCount();
        if (row >= maxDisplayRows) {
            m_tablePackets->removeRow(0);
            row = m_tablePackets->rowCount();
        }

        m_tablePackets->insertRow(row);

        QTableWidgetItem *itemIdx = new QTableWidgetItem(QString::number(frame.index));
        itemIdx->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *itemTime = new QTableWidgetItem(frame.timeString);
        itemTime->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *itemSrc = new QTableWidgetItem(frame.srcMac);
        itemSrc->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *itemDst = new QTableWidgetItem(frame.dstMac);
        itemDst->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *itemType = new QTableWidgetItem(frame.displayProtocol);
        itemType->setTextAlignment(Qt::AlignCenter);
        itemType->setToolTip(frame.etherTypeDesc);

        QTableWidgetItem *itemLen = new QTableWidgetItem(QString::number(frame.frameLength));
        itemLen->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *itemPayload = new QTableWidgetItem(frame.infoSummary);
        itemPayload->setToolTip(frame.infoSummary);

        m_tablePackets->setItem(row, 0, itemIdx);
        m_tablePackets->setItem(row, 1, itemTime);
        m_tablePackets->setItem(row, 2, itemSrc);
        m_tablePackets->setItem(row, 3, itemDst);
        m_tablePackets->setItem(row, 4, itemType);
        m_tablePackets->setItem(row, 5, itemLen);
        m_tablePackets->setItem(row, 6, itemPayload);
        stylePacketRow(row, frame);
    }

    m_tablePackets->setUpdatesEnabled(true);

    if (m_chkAutoScroll->isChecked() && m_tablePackets->rowCount() > 0) {
        m_tablePackets->scrollToBottom();
    }

    m_lblFilterInfo->setText(QString("当前显示: %1 / %2 帧 (总收: %3 帧)")
                                .arg(m_tablePackets->rowCount())
                                .arg(m_allFrames.size())
                                .arg(m_totalRxPackets));
}

static bool evalWiresharkAtom(const EthernetFrame &frame, QString atom)
{
    atom = atom.trimmed();
    if (atom.isEmpty()) return true;

    while (atom.startsWith('(') && atom.endsWith(')') && atom.size() >= 2) {
        atom = atom.mid(1, atom.size() - 2).trimmed();
    }

    bool negate = false;
    if (atom.startsWith('!')) {
        negate = true;
        atom = atom.mid(1).trimmed();
    } else if (atom.startsWith("not ", Qt::CaseInsensitive)) {
        negate = true;
        atom = atom.mid(4).trimmed();
    }

    auto finish = [negate](bool v) { return negate ? !v : v; };

    const QStringList ops = {"==", "!=", ">=", "<=", ">", "<", " contains "};
    for (const QString &op : ops) {
        int pos = atom.indexOf(op, 0, Qt::CaseInsensitive);
        if (pos > 0) {
            QString field = atom.left(pos).trimmed().toLower();
            QString val = atom.mid(pos + op.length()).trimmed();
            if ((val.startsWith('"') && val.endsWith('"')) || (val.startsWith('\'') && val.endsWith('\''))) {
                val = val.mid(1, val.size() - 2);
            }
            bool isNeq = (op == "!=");
            bool isContains = (op.trimmed().toLower() == "contains");

            auto matchStr = [&](const QString &actual) -> bool {
                if (isContains) return actual.contains(val, Qt::CaseInsensitive);
                bool eq = (actual.compare(val, Qt::CaseInsensitive) == 0);
                return isNeq ? !eq : eq;
            };
            auto matchInt = [&](int actual) -> bool {
                bool ok = false;
                int target = val.startsWith("0x", Qt::CaseInsensitive) ? val.mid(2).toInt(&ok, 16) : val.toInt(&ok, 10);
                if (!ok) return false;
                if (op == "==") return actual == target;
                if (op == "!=") return actual != target;
                if (op == ">=") return actual >= target;
                if (op == "<=") return actual <= target;
                if (op == ">")  return actual > target;
                if (op == "<")  return actual < target;
                return false;
            };

            if (field == "ip.src") return finish(!frame.srcIp.isEmpty() && matchStr(frame.srcIp));
            if (field == "ip.dst") return finish(!frame.dstIp.isEmpty() && matchStr(frame.dstIp));
            if (field == "ip.addr") {
                bool m = (!frame.srcIp.isEmpty() && frame.srcIp.compare(val, Qt::CaseInsensitive) == 0) ||
                         (!frame.dstIp.isEmpty() && frame.dstIp.compare(val, Qt::CaseInsensitive) == 0);
                if (isContains) m = frame.srcIp.contains(val, Qt::CaseInsensitive) || frame.dstIp.contains(val, Qt::CaseInsensitive);
                return finish(isNeq ? !m : m);
            }
            if (field == "eth.src") return finish(matchStr(frame.srcMac));
            if (field == "eth.dst") return finish(matchStr(frame.dstMac));
            if (field == "eth.addr") {
                bool m = (frame.srcMac.compare(val, Qt::CaseInsensitive) == 0) ||
                         (frame.dstMac.compare(val, Qt::CaseInsensitive) == 0);
                if (isContains) m = frame.srcMac.contains(val, Qt::CaseInsensitive) || frame.dstMac.contains(val, Qt::CaseInsensitive);
                return finish(isNeq ? !m : m);
            }
            if (field == "eth.type") return finish(matchInt(frame.etherType));
            if (field == "udp.srcport") return finish(frame.ipProtocol.startsWith("UDP") && matchInt(frame.srcPort));
            if (field == "udp.dstport") return finish(frame.ipProtocol.startsWith("UDP") && matchInt(frame.dstPort));
            if (field == "udp.port") {
                if (!frame.ipProtocol.startsWith("UDP")) return finish(false);
                bool m = matchInt(frame.srcPort) || matchInt(frame.dstPort);
                return finish(isNeq ? (matchInt(frame.srcPort) && matchInt(frame.dstPort)) : m);
            }
            if (field == "tcp.srcport") return finish(frame.ipProtocol.startsWith("TCP") && matchInt(frame.srcPort));
            if (field == "tcp.dstport") return finish(frame.ipProtocol.startsWith("TCP") && matchInt(frame.dstPort));
            if (field == "tcp.port") {
                if (!frame.ipProtocol.startsWith("TCP")) return finish(false);
                bool m = matchInt(frame.srcPort) || matchInt(frame.dstPort);
                return finish(isNeq ? (matchInt(frame.srcPort) && matchInt(frame.dstPort)) : m);
            }
            if (field == "port") {
                if (frame.srcPort == 0 && frame.dstPort == 0) return finish(false);
                bool m = matchInt(frame.srcPort) || matchInt(frame.dstPort);
                return finish(isNeq ? (matchInt(frame.srcPort) && matchInt(frame.dstPort)) : m);
            }
            if (field == "frame.len" || field == "len") return finish(matchInt(frame.frameLength));
            if (field == "info") return finish(matchStr(frame.infoSummary));
            if (field == "data" || field == "payload") {
                QString clean = val;
                clean.remove(' ').remove(':');
                bool m = QString(frame.payload.toHex()).contains(clean, Qt::CaseInsensitive) ||
                         QString::fromUtf8(frame.payload).contains(val, Qt::CaseInsensitive);
                return finish(isNeq ? !m : m);
            }
            return finish(false);
        }
    }

    QString low = atom.toLower();
    if (low == "icmp" || low == "ping") return finish(frame.displayProtocol == "ICMP");
    if (low == "udp") return finish(frame.ipProtocol.startsWith("UDP"));
    if (low == "tcp") return finish(frame.ipProtocol.startsWith("TCP"));
    if (low == "arp") return finish(frame.etherType == 0x0806);
    if (low == "ipv4" || low == "ip") return finish(frame.etherType == 0x0800);
    if (low == "ipv6") return finish(frame.etherType == 0x86DD);
    if (low == "ptp") return finish(frame.etherType == 0x88F7);
    if (low == "lldp") return finish(frame.etherType == 0x88CC);
    if (low == "raw" || low == "mac") return finish(frame.isRawMacOnly);
    if (low == "multicast" || low == "mcast") return finish(frame.displayProtocol.contains("组播") || frame.dstMac.startsWith("01:00:5E"));
    if (low == "broadcast" || low == "bcast") return finish(frame.dstMac == "FF:FF:FF:FF:FF:FF");

    bool hit = frame.srcMac.contains(atom, Qt::CaseInsensitive) ||
               frame.dstMac.contains(atom, Qt::CaseInsensitive) ||
               frame.srcIp.contains(atom, Qt::CaseInsensitive) ||
               frame.dstIp.contains(atom, Qt::CaseInsensitive) ||
               frame.displayProtocol.contains(atom, Qt::CaseInsensitive) ||
               frame.infoSummary.contains(atom, Qt::CaseInsensitive) ||
               frame.etherTypeDesc.contains(atom, Qt::CaseInsensitive) ||
               QString("0x%1").arg(frame.etherType, 4, 16, QChar('0')).contains(atom, Qt::CaseInsensitive);
    if (!hit) {
        QString clean = atom;
        clean.remove(' ').remove(':');
        if (!clean.isEmpty()) {
            hit = QString(frame.payload.toHex()).contains(clean, Qt::CaseInsensitive) ||
                  QString::fromUtf8(frame.payload).contains(atom, Qt::CaseInsensitive);
        }
    }
    return finish(hit);
}

static bool evalWiresharkExpression(const EthernetFrame &frame, const QString &expr)
{
    QString norm = expr.trimmed();
    if (norm.isEmpty()) return true;

    norm.replace(QRegularExpression("\\s+or\\s+", QRegularExpression::CaseInsensitiveOption), " || ");
    norm.replace(QRegularExpression("\\s+and\\s+", QRegularExpression::CaseInsensitiveOption), " && ");

    QStringList orBranches = norm.split("||", QString::SkipEmptyParts);
    for (const QString &branch : orBranches) {
        QStringList andTerms = branch.split("&&", QString::SkipEmptyParts);
        bool branchOk = true;
        for (const QString &term : andTerms) {
            if (!evalWiresharkAtom(frame, term)) {
                branchOk = false;
                break;
            }
        }
        if (branchOk) return true;
    }
    return false;
}

bool MainWindow::applyFilter(const EthernetFrame &frame)
{
    if (m_filterRows.isEmpty()) {
        return true;
    }

    for (FilterRowWidget *row : m_filterRows) {
        if (!row || !row->comboTemplate || !row->editFilter) continue;
        int templateIdx = row->comboTemplate->currentIndex();
        QString filter = row->editFilter->text().trimmed();

        // If template requires input (0..7) and filter text is empty, skip this inactive row
        if (templateIdx <= 7 && filter.isEmpty()) {
            continue;
        }

        bool rowMatch = false;
        switch (templateIdx) {
        case 0: // Wireshark 表达式 (默认)
            rowMatch = evalWiresharkExpression(frame, filter);
            break;

        case 1: // 仅源 MAC 地址 (Src MAC)
            rowMatch = frame.srcMac.contains(filter, Qt::CaseInsensitive);
            break;

        case 2: // 仅目的 MAC 地址 (Dst MAC)
            rowMatch = frame.dstMac.contains(filter, Qt::CaseInsensitive);
            break;

        case 3: // 仅源 IP 地址 (Src IP)
            rowMatch = !frame.srcIp.isEmpty() && frame.srcIp.contains(filter, Qt::CaseInsensitive);
            break;

        case 4: // 仅目的 IP 地址 (Dst IP)
            rowMatch = !frame.dstIp.isEmpty() && frame.dstIp.contains(filter, Qt::CaseInsensitive);
            break;

        case 5: // 仅以太网类型 / 协议
            rowMatch = frame.displayProtocol.contains(filter, Qt::CaseInsensitive) ||
                       frame.etherTypeDesc.contains(filter, Qt::CaseInsensitive) ||
                       frame.ipProtocol.contains(filter, Qt::CaseInsensitive) ||
                       QString("0x%1").arg(frame.etherType, 4, 16, QChar('0')).contains(filter, Qt::CaseInsensitive);
            break;

        case 6: // 仅有效载荷 (Payload)
            {
                QString clean = filter;
                clean.remove(' ').remove(':');
                if (QString(frame.payload.toHex()).contains(clean, Qt::CaseInsensitive)) {
                    rowMatch = true;
                } else if (QString::fromUtf8(frame.payload).contains(filter, Qt::CaseInsensitive)) {
                    rowMatch = true;
                }
            }
            break;

        case 7: // 全部字段模糊匹配
            if (frame.srcMac.contains(filter, Qt::CaseInsensitive) ||
                frame.dstMac.contains(filter, Qt::CaseInsensitive) ||
                (!frame.srcIp.isEmpty() && frame.srcIp.contains(filter, Qt::CaseInsensitive)) ||
                (!frame.dstIp.isEmpty() && frame.dstIp.contains(filter, Qt::CaseInsensitive)) ||
                frame.displayProtocol.contains(filter, Qt::CaseInsensitive) ||
                frame.infoSummary.contains(filter, Qt::CaseInsensitive) ||
                frame.etherTypeDesc.contains(filter, Qt::CaseInsensitive) ||
                QString("0x%1").arg(frame.etherType, 4, 16, QChar('0')).contains(filter, Qt::CaseInsensitive)) {
                rowMatch = true;
            } else {
                QString clean = filter;
                clean.remove(' ').remove(':');
                if (QString(frame.payload.toHex()).contains(clean, Qt::CaseInsensitive)) {
                    rowMatch = true;
                }
            }
            break;

        case 8: // [预设] 自定义实验协议
            rowMatch = (frame.etherType == 0x88B5 || frame.etherType == 0x88B6);
            break;

        case 9: // [预设] 广播报文
            rowMatch = (frame.dstMac.compare("FF:FF:FF:FF:FF:FF", Qt::CaseInsensitive) == 0);
            break;

        default:
            rowMatch = true;
            break;
        }

        if (!rowMatch) {
            return false;
        }
    }

    return true;
}

void MainWindow::addFilterRow(int templateIdx, const QString &text)
{
    if (m_filterRows.size() >= MAX_FILTER_ROWS) {
        return;
    }

    FilterRowWidget *row = new FilterRowWidget();
    row->container = new QWidget(this);
    QHBoxLayout *rowLayout = new QHBoxLayout(row->container);
    rowLayout->setContentsMargins(0, 0, 0, 0);
    rowLayout->setSpacing(6);

    row->lblTitle = new QLabel("过滤模版:", row->container);
    row->lblTitle->setMinimumWidth(65);
    row->lblTitle->setStyleSheet(QString("color: %1; font-weight: bold;").arg(m_palette.labelAccent));

    row->comboTemplate = new QComboBox(row->container);
    row->comboTemplate->setItemDelegate(new QStyledItemDelegate(row->comboTemplate));
    row->comboTemplate->setFixedWidth(205);
    populateFilterTemplateCombo(row->comboTemplate);

    row->editFilter = new QLineEdit(row->container);
    row->editFilter->setObjectName("filterInput");
    row->editFilter->setText(text);

    row->btnAdd = new QPushButton("+", row->container);
    row->btnAdd->setToolTip("添加一个过滤选项 (最多4个)");
    row->btnAdd->setStyleSheet("QPushButton { color: #38bdf8; font-size: 15px; font-weight: bold; padding: 0; min-width: 26px; max-width: 26px; min-height: 24px; max-height: 24px; border-radius: 4px; } QPushButton:hover { background-color: #0284c7; color: white; }");
    connect(row->btnAdd, &QPushButton::clicked, this, [this]() {
        addFilterRow();
    });

    row->btnRemove = new QPushButton("-", row->container);
    row->btnRemove->setToolTip("删除此过滤选项");
    row->btnRemove->setStyleSheet("QPushButton { color: #f87171; font-size: 15px; font-weight: bold; padding: 0; min-width: 26px; max-width: 26px; min-height: 24px; max-height: 24px; border-radius: 4px; } QPushButton:hover { background-color: #dc2626; color: white; }");
    connect(row->btnRemove, &QPushButton::clicked, this, [this, row]() {
        removeFilterRow(row);
    });

    connect(row->comboTemplate, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this, row](int idx) {
        onFilterRowTemplateChanged(row, idx);
    });

    connect(row->editFilter, &QLineEdit::textChanged, this, [this]() {
        onFilterChanged();
    });

    rowLayout->addWidget(row->lblTitle);
    rowLayout->addWidget(row->comboTemplate);
    rowLayout->addWidget(row->editFilter, 1);
    rowLayout->addWidget(row->btnAdd);
    rowLayout->addWidget(row->btnRemove);

    m_filterRows.append(row);
    m_filterRowsLayout->addWidget(row->container);

    row->comboTemplate->setCurrentIndex(templateIdx);
    onFilterRowTemplateChanged(row, templateIdx);

    updateFilterRowUi();
    onFilterChanged();
}

void MainWindow::removeFilterRow(FilterRowWidget *row)
{
    if (!row || m_filterRows.size() <= 1) {
        return;
    }

    int idx = m_filterRows.indexOf(row);
    if (idx >= 0) {
        m_filterRows.removeAt(idx);
        m_filterRowsLayout->removeWidget(row->container);
        row->container->deleteLater();
        delete row;
    }

    updateFilterRowUi();
    onFilterChanged();
}

void MainWindow::updateFilterRowUi()
{
    int count = m_filterRows.size();
    for (int i = 0; i < count; ++i) {
        FilterRowWidget *row = m_filterRows[i];
        if (!row) continue;
        row->lblTitle->setText(count == 1 ? "过滤模版:" : QString("过滤选项 %1:").arg(i + 1));
        row->btnAdd->setEnabled(count < MAX_FILTER_ROWS);
        row->btnRemove->setEnabled(count > 1);
        row->btnRemove->setVisible(count > 1);
    }
}

void MainWindow::populateFilterTemplateCombo(QComboBox *combo)
{
    if (!combo) return;
    int prevIdx = combo->currentIndex();
    combo->blockSignals(true);
    combo->clear();
    if (m_lang == AppLang::EnUS) {
        combo->addItem("Wireshark Expr (Default)", 0);
        combo->addItem("Source MAC Only", 1);
        combo->addItem("Destination MAC Only", 2);
        combo->addItem("Source IP Only", 3);
        combo->addItem("Destination IP Only", 4);
        combo->addItem("Protocol / EtherType", 5);
        combo->addItem("Payload Only", 6);
        combo->addItem("Fuzzy Match All Fields", 7);
        combo->addItem("[Preset] Custom L2 (88B5/B6)", 8);
        combo->addItem("[Preset] Broadcast Frames", 9);
    } else {
        combo->addItem("Wireshark 表达式 (默认)", 0);
        combo->addItem("仅源 MAC 地址 (Src MAC)", 1);
        combo->addItem("仅目的 MAC 地址 (Dst MAC)", 2);
        combo->addItem("仅源 IP 地址 (Src IP)", 3);
        combo->addItem("仅目的 IP 地址 (Dst IP)", 4);
        combo->addItem("仅以太网类型 / 协议", 5);
        combo->addItem("仅有效载荷 (Payload)", 6);
        combo->addItem("全部字段模糊匹配", 7);
        combo->addItem("[预设] 自定义实验协议", 8);
        combo->addItem("[预设] 广播报文 (Broadcast)", 9);
    }
    if (prevIdx >= 0 && prevIdx < combo->count()) {
        combo->setCurrentIndex(prevIdx);
    }
    combo->blockSignals(false);
}

void MainWindow::onFilterRowTemplateChanged(FilterRowWidget *row, int index)
{
    if (!row || !row->editFilter) return;
    switch (index) {
    case 0:
        row->editFilter->setEnabled(true);
        row->editFilter->setPlaceholderText(trUi(
            "输入 Wireshark 表达式，如: icmp || udp.port == 5000 || ip.addr == 192.168.1.1 && !arp",
            "Enter Wireshark expr, e.g. icmp || udp.port == 5000 || ip.addr == 192.168.1.1 && !arp"));
        break;
    case 1:
        row->editFilter->setEnabled(true);
        row->editFilter->setPlaceholderText(trUi(
            "输入要过滤的源 MAC 地址，例如: 9C:7B:EF:4F:88:75",
            "Enter source MAC address, e.g. 9C:7B:EF:4F:88:75"));
        break;
    case 2:
        row->editFilter->setEnabled(true);
        row->editFilter->setPlaceholderText(trUi(
            "输入要过滤的目的 MAC 地址，例如: FF:FF:FF:FF:FF:FF",
            "Enter destination MAC address, e.g. FF:FF:FF:FF:FF:FF"));
        break;
    case 3:
        row->editFilter->setEnabled(true);
        row->editFilter->setPlaceholderText(trUi(
            "输入要过滤的源 IP 地址，例如: 192.168.1.100",
            "Enter source IP address, e.g. 192.168.1.100"));
        break;
    case 4:
        row->editFilter->setEnabled(true);
        row->editFilter->setPlaceholderText(trUi(
            "输入要过滤的目的 IP 地址，例如: 192.168.1.1",
            "Enter destination IP address, e.g. 192.168.1.1"));
        break;
    case 5:
        row->editFilter->setEnabled(true);
        row->editFilter->setPlaceholderText(trUi(
            "输入协议或以太网类型，例如: ICMP, UDP, TCP, ARP, 0x88B5",
            "Enter protocol or EtherType, e.g. ICMP, UDP, TCP, ARP, 0x88B5"));
        break;
    case 6:
        row->editFilter->setEnabled(true);
        row->editFilter->setPlaceholderText(trUi(
            "输入有效载荷 HEX 字符串 (如 55 AA) 或 ASCII 文本...",
            "Enter payload HEX (e.g. 55 AA) or ASCII text..."));
        break;
    case 7:
        row->editFilter->setEnabled(true);
        row->editFilter->setPlaceholderText(trUi(
            "全部字段模糊匹配 (支持 IP、MAC、协议、Info、载荷 Hex 等)...",
            "Fuzzy match across IP, MAC, Protocol, Info, Payload..."));
        break;
    case 8:
        row->editFilter->setEnabled(false);
        row->editFilter->setPlaceholderText(trUi(
            "已启用预设规则: 仅接收 0x88B5 / 0x88B6 自定义实验报文",
            "Preset active: Only 0x88B5 / 0x88B6 custom L2 frames"));
        break;
    case 9:
        row->editFilter->setEnabled(false);
        row->editFilter->setPlaceholderText(trUi(
            "已启用预设规则: 仅接收目的 MAC 为 FF:FF:FF:FF:FF:FF 的广播报文",
            "Preset active: Only broadcast frames (FF:FF:FF:FF:FF:FF)"));
        break;
    }
    onFilterChanged();
}

void MainWindow::setOrAddFilter(int templateIdx, const QString &text)
{
    if (m_filterRows.isEmpty()) {
        addFilterRow(templateIdx, text);
        return;
    }

    // If first row is empty, use it
    if (m_filterRows[0]->editFilter->text().isEmpty() && m_filterRows.size() == 1) {
        m_filterRows[0]->comboTemplate->setCurrentIndex(templateIdx);
        m_filterRows[0]->editFilter->setText(text);
        return;
    }

    // If under 4 rows, add a new row
    if (m_filterRows.size() < MAX_FILTER_ROWS) {
        addFilterRow(templateIdx, text);
    } else {
        // Overwrite the last row
        m_filterRows.last()->comboTemplate->setCurrentIndex(templateIdx);
        m_filterRows.last()->editFilter->setText(text);
    }
}

void MainWindow::onFilterChanged()
{
    if (!m_tablePackets) {
        return;
    }

    m_tablePackets->setRowCount(0);

    m_tablePackets->setUpdatesEnabled(false);
    for (const EthernetFrame &frame : m_allFrames) {
        if (!applyFilter(frame)) {
            continue;
        }

        int row = m_tablePackets->rowCount();
        m_tablePackets->insertRow(row);

        QTableWidgetItem *itemIdx = new QTableWidgetItem(QString::number(frame.index));
        itemIdx->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *itemTime = new QTableWidgetItem(frame.timeString);
        itemTime->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *itemSrc = new QTableWidgetItem(frame.srcMac);
        itemSrc->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *itemDst = new QTableWidgetItem(frame.dstMac);
        itemDst->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *itemType = new QTableWidgetItem(frame.displayProtocol);
        itemType->setTextAlignment(Qt::AlignCenter);
        itemType->setToolTip(frame.etherTypeDesc);

        QTableWidgetItem *itemLen = new QTableWidgetItem(QString::number(frame.frameLength));
        itemLen->setTextAlignment(Qt::AlignCenter);

        QTableWidgetItem *itemPayload = new QTableWidgetItem(frame.infoSummary);
        itemPayload->setToolTip(frame.infoSummary);

        m_tablePackets->setItem(row, 0, itemIdx);
        m_tablePackets->setItem(row, 1, itemTime);
        m_tablePackets->setItem(row, 2, itemSrc);
        m_tablePackets->setItem(row, 3, itemDst);
        m_tablePackets->setItem(row, 4, itemType);
        m_tablePackets->setItem(row, 5, itemLen);
        m_tablePackets->setItem(row, 6, itemPayload);
        stylePacketRow(row, frame);
    }
    m_tablePackets->setUpdatesEnabled(true);

    if (m_lblFilterInfo) {
        m_lblFilterInfo->setText(QString("当前显示: %1 / %2 帧")
                                    .arg(m_tablePackets->rowCount())
                                    .arg(m_allFrames.size()));
    }
}

void MainWindow::onPacketTableSelectionChanged()
{
    int row = m_tablePackets->currentRow();
    if (row < 0 || row >= m_tablePackets->rowCount()) {
        return;
    }

    QTableWidgetItem *itemIdx = m_tablePackets->item(row, 0);
    if (!itemIdx) return;

    int frameIndex = itemIdx->text().toInt();
    if (frameIndex <= 0 || frameIndex > m_allFrames.size()) {
        return;
    }

    const EthernetFrame &frame = m_allFrames[frameIndex - 1];

    // 1. Build Wireshark-style Layered Protocol Tree
    m_treeDetails->clear();

    QTreeWidgetItem *rootFrame = new QTreeWidgetItem(m_treeDetails);
    rootFrame->setText(0, QString("Frame %1 (%2 bytes on wire)").arg(frame.index).arg(frame.frameLength));
    rootFrame->setText(1, QString("%1  |  %2").arg(frame.timeString, frame.isRawMacOnly ? "纯 MAC 二层帧" : frame.displayProtocol));
    rootFrame->setData(0, Qt::UserRole, 0);
    rootFrame->setData(0, Qt::UserRole + 1, frame.frameLength);

    QList<ProtocolLayerInfo> layers = frame.getLayeredBreakdown();
    for (const ProtocolLayerInfo &layer : layers) {
        QTreeWidgetItem *layerItem = new QTreeWidgetItem(m_treeDetails);
        layerItem->setText(0, layer.title);
        layerItem->setText(1, layer.summary);
        layerItem->setData(0, Qt::UserRole, layer.byteOffset);
        layerItem->setData(0, Qt::UserRole + 1, layer.byteLength);

        for (const EthernetFieldInfo &f : layer.fields) {
            QTreeWidgetItem *child = new QTreeWidgetItem(layerItem);
            child->setText(0, f.name);
            child->setText(1, f.value);
            child->setData(0, Qt::UserRole, f.byteOffset);
            child->setData(0, Qt::UserRole + 1, f.byteLength);
        }
        layerItem->setExpanded(true);
    }

    rootFrame->setExpanded(true);

    // 2. Display Raw Hex / ASCII
    m_hexViewer->setData(frame.rawData);
}

void MainWindow::onDetailTreeItemClicked(QTreeWidgetItem *item, int column)
{
    Q_UNUSED(column);
    if (!item) return;

    QVariant varOffset = item->data(0, Qt::UserRole);
    QVariant varLen = item->data(0, Qt::UserRole + 1);

    if (varOffset.isValid() && varLen.isValid()) {
        int offset = varOffset.toInt();
        int len = varLen.toInt();
        m_hexViewer->setHighlight(offset, len);
    } else {
        m_hexViewer->clearHighlight();
    }
}

QByteArray MainWindow::parsePayloadInput()
{
    QString text = m_editPayload->toPlainText().trimmed();
    if (text.isEmpty()) return QByteArray();

    if (m_radioAsciiPayload->isChecked()) {
        return text.toUtf8();
    } else {
        // Hex mode: strip spaces, colons, newlines
        QString clean = text;
        clean.remove(' ');
        clean.remove('\n');
        clean.remove('\r');
        clean.remove('\t');
        clean.remove(':');
        clean.remove('-');
        return QByteArray::fromHex(clean.toLatin1());
    }
}

void MainWindow::updateDatFileInfoDisplay()
{
    if (m_datFileData.isEmpty()) return;

    QFileInfo fi(m_datFilePath);
    qint64 totalBytes = m_datFileData.size();
    double kb = totalBytes / 1024.0;
    double mb = totalBytes / (1024.0 * 1024.0);

    bool isFragment = m_chkDatFragment ? m_chkDatFragment->isChecked() : true;
    int chunkSize = m_spinDatChunkSize ? m_spinDatChunkSize->value() : 1460;
    int totalSlices = (totalBytes + chunkSize - 1) / chunkSize;

    QString infoText;
    infoText += "======================================================================\n";
    infoText += QString("【已载入外部发送文件】 %1\n").arg(fi.fileName());
    infoText += "----------------------------------------------------------------------\n";
    infoText += QString("• 文件名称: %1\n").arg(fi.fileName());
    infoText += QString("• 文件大小: %1 字节 (%2 KB / %3 MB)\n")
                    .arg(QLocale().toString(totalBytes))
                    .arg(QString::number(kb, 'f', 2))
                    .arg(QString::number(mb, 'f', 2));
    infoText += QString("• 存储路径: %1\n").arg(fi.absoluteFilePath());
    if (isFragment) {
        infoText += QString("• 发送模式: 分片发送 (单帧载荷上限: %1 字节)\n").arg(chunkSize);
        infoText += QString("• 预计分片: 共 %1 帧 (未勾选定时发送时每次点击发送一帧并步进下一帧；勾选定时发送时按周期逐帧流式发出)\n").arg(totalSlices);
    } else {
        infoText += QString("• 发送模式: 单帧整体发送 (单帧载荷: %1 字节)\n").arg(totalBytes);
        infoText += "• 注意事项: 单帧超长发送 (> 1514 字节) 需要物理网卡硬件及系统开启巨型帧 (Jumbo Frame)\n";
    }
    infoText += "• 状态说明: 文件已载入高速内存，点击「发送 MAC 帧」单步发送下一帧，或勾选「定时循环发送」后点击按钮启动连续发送。\n";
    infoText += "======================================================================\n";
    infoText += "（说明：文件模式下直接从内存读取发送，无需在界面渲染原始二进制数据；如需手动输入十六进制，请点击上方「✕ 取消文件」）";

    m_editPayload->setPlainText(infoText);
    m_editPayload->setReadOnly(true);
}

void MainWindow::onLoadDatFile()
{
    QString filePath = QFileDialog::getOpenFileName(
        this, "选择数据文件", "",
        "数据文件 (*.dat *.bin *.hex *.txt);;所有文件 (*.*)"
    );
    if (filePath.isEmpty()) return;

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "打开文件失败", QString("无法读取文件: %1\n%2").arg(filePath, file.errorString()));
        return;
    }

    m_datFileData = file.readAll();
    m_datFilePath = filePath;
    file.close();

    m_datBanner->setVisible(true);
    updateDatFileInfoDisplay();

    QFileInfo fi(filePath);
    statusBar()->showMessage(QString("已加载数据文件: %1 (%2 字节)").arg(fi.fileName()).arg(m_datFileData.size()), 4000);
}

void MainWindow::onClearDatFile()
{
    m_datFileData.clear();
    m_datFilePath.clear();
    m_datBanner->setVisible(false);
    m_editPayload->setReadOnly(false);
    m_editPayload->setPlainText("00 01 02 03 04 05 06 07 08 09 0A 0B 0C 0D 0E 0F\n10 11 12 13 14 15 16 17 18 19 1A 1B 1C 1D 1E 1F");
    statusBar()->showMessage("已清除加载的数据文件，恢复载荷手动编辑模式", 3000);
}

void MainWindow::onSendSinglePacket()
{
    if (m_chkLoopSend->isChecked()) {
        if (m_loopSendTimer->isActive()) {
            stopLoopSending();
        } else {
            startLoopSending();
        }
        return;
    }

    sendOnePacketStep();
}

void MainWindow::sendOnePacketStep()
{
    int idx = m_comboAdapters->currentIndex();
    if (idx < 0 || idx >= m_interfaces.size()) {
        QMessageBox::warning(this, "警告", "请先选择一个发送网卡！");
        return;
    }

    QString devName = m_interfaces[idx].name;
    if (!m_driver->isCapturing() || m_driver->currentDeviceName() != devName) {
        // Auto open if not capturing or device changed
        if (!m_driver->openDevice(devName, m_chkPromisc->isChecked())) {
            QMessageBox::critical(this, "错误", "无法打开网卡进行发送！请检查网卡状态或以管理员权限运行。");
            return;
        }
        m_btnStartStop->setText(" 停止监听");
        m_btnStartStop->setIcon(QIcon(":/resources/icons/stop.svg"));
        m_btnStartStop->setObjectName("btnStop");
        m_btnStartStop->setStyle(m_btnStartStop->style());
        m_comboAdapters->setEnabled(false);
        m_btnRefresh->setEnabled(false);
        m_chkPromisc->setEnabled(false);
        m_statusDriver->setText(QString(" 状态: 正在监听 %1").arg(m_interfaces[idx].friendlyName));
    }

    quint32 currentMtu = m_interfaces[idx].mtu > 0 ? m_interfaces[idx].mtu : 1500;
    quint32 maxFrameLength = currentMtu + 14;

    // Check if .dat file data is loaded
    if (!m_datFileData.isEmpty()) {
        int chunkSize = m_spinDatChunkSize ? m_spinDatChunkSize->value() : 1460;
        int totalBytes = m_datFileData.size();
        int totalSlices = (totalBytes + chunkSize - 1) / chunkSize;

        if (m_chkDatFragment->isChecked() && totalBytes > chunkSize) {
            // Step-by-step: send one slice each click!
            if (m_datSendOffset >= totalBytes) {
                m_datSendOffset = 0; // Wrap around to first frame for new cycle
            }

            int thisChunk = qMin(chunkSize, totalBytes - m_datSendOffset);
            int currentSliceIdx = m_datSendOffset / chunkSize;
            QByteArray slicePayload = m_datFileData.mid(m_datSendOffset, thisChunk);
            QByteArray frameData = buildTxFrame(slicePayload);

            QString err;
            bool ok = m_driver->sendFrame(frameData, &err);
            if (!ok) {
                // Auto-reopen retry on stale handle
                if (m_driver->openDevice(devName, m_chkPromisc->isChecked())) {
                    ok = m_driver->sendFrame(frameData, &err);
                }
            }

            if (ok) {
                m_totalTxPackets++;
                m_totalTxBytes += frameData.size();
                m_datSendOffset += thisChunk;

                if (m_datSendOffset >= totalBytes) {
                    setTxStatus(QString("文件单步发送完毕: 第 %1/%2 帧 (%3 字节)")
                                  .arg(currentSliceIdx + 1).arg(totalSlices).arg(frameData.size()),
                                QString("[本轮已完成，再点将从头发送 | 共发: %1 帧]").arg(m_totalTxPackets),
                                "#34d399");
                } else {
                    setTxStatus(QString("文件单步发送: 第 %1/%2 帧 (%3 字节)")
                                  .arg(currentSliceIdx + 1).arg(totalSlices).arg(frameData.size()),
                                QString("[共发: %1 帧]").arg(m_totalTxPackets),
                                "#34d399");
                }
            } else {
                if (static_cast<quint32>(frameData.size()) > maxFrameLength) {
                    QString mainErr = QString("发送失败: 单帧超长 (%1 字节 > 网卡上限 %2 字节 / MTU %3)")
                                        .arg(frameData.size())
                                        .arg(maxFrameLength)
                                        .arg(currentMtu);
                    QString subErr = "💡 建议: 请在 Windows 网卡属性开启「巨型帧 (Jumbo Frame)」或调小分片大小";
                    setTxStatus(mainErr, subErr, "#ef4444", true);
                } else {
                    QString mainErr = QString("发送失败: %1 (帧长 %2 字节)")
                                        .arg(err.isEmpty() ? "底层驱动发送失败" : err)
                                        .arg(frameData.size());
                    QString subErr = frameData.size() > 1514 ? "💡 提示: 帧长超过 1514 字节，请确认网卡已开启巨型帧" : "";
                    setTxStatus(mainErr, subErr, "#ef4444", true);
                }
            }
            return;
        } else {
            // Send whole .dat buffer as single frame
            QByteArray frameData = buildTxFrame(m_datFileData);
            QString err;
            bool ok = m_driver->sendFrame(frameData, &err);
            if (!ok) {
                if (m_driver->openDevice(devName, m_chkPromisc->isChecked())) {
                    ok = m_driver->sendFrame(frameData, &err);
                }
            }

            if (ok) {
                m_totalTxPackets++;
                m_totalTxBytes += frameData.size();
                setTxStatus(QString(".dat 单帧发送成功! 长度: %1 字节 (共发: %2 帧)")
                              .arg(frameData.size())
                              .arg(m_totalTxPackets),
                            "", "#34d399");
            } else {
                if (static_cast<quint32>(frameData.size()) > maxFrameLength) {
                    QString mainErr = QString("发送失败: 单帧超长 (%1 字节 > 网卡上限 %2 字节 / MTU %3)")
                                        .arg(frameData.size())
                                        .arg(maxFrameLength)
                                        .arg(currentMtu);
                    QString subErr = "💡 建议: 请在 Windows 网卡属性开启「巨型帧 (Jumbo Frame)」或勾选「分片发送」";
                    setTxStatus(mainErr, subErr, "#ef4444", true);
                } else {
                    QString mainErr = QString("发送失败: %1 (帧长 %2 字节)")
                                        .arg(err.isEmpty() ? "底层驱动发送失败" : err)
                                        .arg(frameData.size());
                    QString subErr = frameData.size() > 1514 ? "💡 提示: 帧长超过 1514 字节，请确认网卡已开启巨型帧" : "";
                    setTxStatus(mainErr, subErr, "#ef4444", true);
                }
            }
            return;
        }
    }

    // Normal payload from text editor
    QByteArray payload = parsePayloadInput();
    QByteArray frameData = buildTxFrame(payload);

    QString err;
    bool ok = m_driver->sendFrame(frameData, &err);
    if (!ok) {
        if (m_driver->openDevice(devName, m_chkPromisc->isChecked())) {
            ok = m_driver->sendFrame(frameData, &err);
        }
    }

    if (ok) {
        m_totalTxPackets++;
        m_totalTxBytes += frameData.size();
        setTxStatus(QString("发送成功! 长度: %1 字节 (共发: %2 帧)")
                      .arg(frameData.size())
                      .arg(m_totalTxPackets),
                    "", "#34d399");
    } else {
        if (static_cast<quint32>(frameData.size()) > maxFrameLength) {
            QString mainErr = QString("发送失败: 单帧超长 (%1 字节 > 网卡上限 %2 字节 / MTU %3)")
                                .arg(frameData.size())
                                .arg(maxFrameLength)
                                .arg(currentMtu);
            QString subErr = "💡 建议: 请在 Windows 网卡高级属性开启「巨型帧 (Jumbo Frame)」";
            setTxStatus(mainErr, subErr, "#ef4444", true);
        } else {
            QString mainErr = QString("发送失败: %1 (帧长 %2 字节)")
                                .arg(err.isEmpty() ? "底层驱动发送失败" : err)
                                .arg(frameData.size());
            QString subErr = frameData.size() > 1514 ? "💡 提示: 帧长超过 1514 字节，请确认网卡已开启巨型帧" : "";
            setTxStatus(mainErr, subErr, "#ef4444", true);
        }
    }
}

void MainWindow::startLoopSending()
{
    int idx = m_comboAdapters->currentIndex();
    if (idx < 0 || idx >= m_interfaces.size()) {
        QMessageBox::warning(this, "警告", "请先选择一个发送网卡！");
        return;
    }

    QString devName = m_interfaces[idx].name;
    if (!m_driver->isCapturing() || m_driver->currentDeviceName() != devName) {
        if (!m_driver->openDevice(devName, m_chkPromisc->isChecked())) {
            QMessageBox::critical(this, "错误", "无法打开网卡进行发送！请检查网卡状态或以管理员权限运行。");
            return;
        }
        m_btnStartStop->setText(" 停止监听");
        m_btnStartStop->setIcon(QIcon(":/resources/icons/stop.svg"));
        m_btnStartStop->setObjectName("btnStop");
        m_btnStartStop->setStyle(m_btnStartStop->style());
        m_comboAdapters->setEnabled(false);
        m_btnRefresh->setEnabled(false);
        m_chkPromisc->setEnabled(false);
        m_statusDriver->setText(QString(" 状态: 正在监听 %1").arg(m_interfaces[idx].friendlyName));
    }

    m_loopSentCount = 0;
    int interval = m_spinInterval->value();
    m_loopSendTimer->start(interval);

    // Switch button to Stop mode
    m_btnSend->setText(trUi(" 停止", " Stop"));
    m_btnSend->setIcon(QIcon(":/resources/icons/stop.svg"));
    m_btnSend->setObjectName("btnStop");
    m_btnSend->setStyle(m_btnSend->style());

    m_spinInterval->setEnabled(false);
    m_spinLoopCount->setEnabled(false);

    setTxStatus("正在定时循环发送...", "", "#ffd700");

    // Send first frame right away
    onLoopSendTimer();
}

void MainWindow::stopLoopSending()
{
    m_loopSendTimer->stop();

    // Switch button back to Send mode
    m_btnSend->setText(trUi(" 发送", " Send"));
    m_btnSend->setIcon(QIcon(":/resources/icons/send.svg"));
    m_btnSend->setObjectName("btnSend");
    m_btnSend->setStyle(m_btnSend->style());

    m_spinInterval->setEnabled(true);
    m_spinLoopCount->setEnabled(true);

    setTxStatus(QString("定时发送已停止 (共发: %1 帧)").arg(m_totalTxPackets), "", "#a0a0b0");
}

void MainWindow::onResetTxCount()
{
    m_totalTxPackets = 0;
    m_totalTxBytes = 0;
    m_lastTxPackets = 0;
    m_lastTxBytes = 0;
    m_loopSentCount = 0;
    m_datSendOffset = 0;
    setTxStatus("发送计数已清零 (共发: 0 帧)", "", "#94a3b8");
    if (m_statusTxStats) {
        m_statusTxStats->setText("Tx: 0 帧 / 0.0 KB");
    }
}

void MainWindow::setTxStatus(const QString &mainMsg, const QString &subMsg, const QString &colorHex, bool notifyStatusBar)
{
    if (!m_lblTxStatus) return;

    if (subMsg.isEmpty()) {
        m_lblTxStatus->setText(mainMsg);
        m_lblTxStatus->setToolTip(mainMsg);
    } else {
        m_lblTxStatus->setText(QString("%1\n%2").arg(mainMsg, subMsg));
        m_lblTxStatus->setToolTip(QString("%1\n%2").arg(mainMsg, subMsg));
    }
    m_lblTxStatus->setStyleSheet(QString("color: %1; font-size: 12px; line-height: 1.3;").arg(colorHex));

    if (notifyStatusBar && statusBar()) {
        QString sbMsg = subMsg.isEmpty() ? mainMsg : QString("%1  |  %2").arg(mainMsg, subMsg);
        statusBar()->showMessage(sbMsg, 8000);
    }
}

void MainWindow::onLoopSendToggled(bool checked)
{
    if (!checked && m_loopSendTimer->isActive()) {
        stopLoopSending();
    }
}

void MainWindow::onLoopSendTimer()
{
    if (!m_loopSendTimer->isActive()) {
        return;
    }

    int idx = m_comboAdapters->currentIndex();
    if (idx < 0 || idx >= m_interfaces.size()) {
        stopLoopSending();
        QMessageBox::warning(this, "警告", "请先选择一个发送网卡！");
        return;
    }

    QString devName = m_interfaces[idx].name;
    if (!m_driver->isCapturing() || m_driver->currentDeviceName() != devName) {
        if (!m_driver->openDevice(devName, m_chkPromisc->isChecked())) {
            stopLoopSending();
            QMessageBox::critical(this, "错误", "无法打开网卡进行发送！请检查网卡状态或以管理员权限运行。");
            return;
        }
        m_btnStartStop->setText(" 停止监听");
        m_btnStartStop->setIcon(QIcon(":/resources/icons/stop.svg"));
        m_btnStartStop->setObjectName("btnStop");
        m_btnStartStop->setStyle(m_btnStartStop->style());
        m_comboAdapters->setEnabled(false);
        m_btnRefresh->setEnabled(false);
        m_chkPromisc->setEnabled(false);
        m_statusDriver->setText(QString(" 状态: 正在监听 %1").arg(m_interfaces[idx].friendlyName));
    }

    QString dstMac = m_editDstMac->text().trimmed();
    QString srcMac = m_editSrcMac->text().trimmed();

    QString typeText = m_comboEtherType->currentText().trimmed();
    quint16 etherType = 0x88B5;
    if (typeText.startsWith("0x", Qt::CaseInsensitive)) {
        QString hexSub = typeText.mid(2, 4);
        bool ok = false;
        quint16 val = hexSub.toUShort(&ok, 16);
        if (ok) etherType = val;
    } else {
        bool ok = false;
        quint16 val = typeText.toUShort(&ok, 16);
        if (ok) etherType = val;
    }

    bool padTo60 = m_chkPadTo60->isChecked();
    quint32 currentMtu = m_interfaces[idx].mtu > 0 ? m_interfaces[idx].mtu : 1500;
    quint32 maxFrameLength = currentMtu + 14;

    if (!m_datFileData.isEmpty() && m_chkDatFragment->isChecked()) {
        // Stream progressive file slice by slice with exact interval timer!
        int chunkSize = m_spinDatChunkSize ? m_spinDatChunkSize->value() : 1460;
        int totalBytes = m_datFileData.size();
        int totalSlices = (totalBytes + chunkSize - 1) / chunkSize;

        if (m_datSendOffset >= totalBytes) {
            m_datSendOffset = 0;
            m_loopSentCount++;
            int maxCount = m_spinLoopCount->value();
            if (maxCount > 0 && m_loopSentCount >= maxCount) {
                stopLoopSending();
                setTxStatus(QString(".dat 文件已完成指定 %1 轮发送").arg(m_loopSentCount),
                            QString("[共发: %1 帧]").arg(m_totalTxPackets),
                            "#34d399");
                return;
            }
        }

        int thisChunk = qMin(chunkSize, totalBytes - m_datSendOffset);
        int currentSliceIdx = m_datSendOffset / chunkSize;
        QByteArray slicePayload = m_datFileData.mid(m_datSendOffset, thisChunk);
        QByteArray frameData = EthernetFrame::build(dstMac, srcMac, etherType, slicePayload, padTo60);

        QString err;
        bool ok = m_driver->sendFrame(frameData, &err);
        if (!ok) {
            // One-time auto-reopen retry on stale handle
            if (m_driver->openDevice(devName, m_chkPromisc->isChecked())) {
                ok = m_driver->sendFrame(frameData, &err);
            }
        }

        if (ok) {
            m_totalTxPackets++;
            m_totalTxBytes += frameData.size();
            m_datSendOffset += thisChunk;
            setTxStatus(QString("定时发送中: 文件第 %1/%2 帧 (%3 字节)")
                          .arg(currentSliceIdx + 1)
                          .arg(totalSlices)
                          .arg(frameData.size()),
                        QString("[共发: %1 帧]").arg(m_totalTxPackets),
                        "#ffd700");
        } else {
            stopLoopSending();
            if (static_cast<quint32>(frameData.size()) > maxFrameLength) {
                QString mainErr = QString("定时发送中断: 单帧超长 (%1 字节 > 网卡上限 %2 字节 / MTU %3)")
                                    .arg(frameData.size())
                                    .arg(maxFrameLength)
                                    .arg(currentMtu);
                QString subErr = "💡 建议: 请在 Windows 网卡属性开启「巨型帧 (Jumbo Frame)」或调小分片大小";
                setTxStatus(mainErr, subErr, "#ef4444", true);
            } else {
                QString mainErr = QString("定时发送中断: %1 (帧长 %2 字节)")
                                    .arg(err.isEmpty() ? "底层驱动发送失败" : err)
                                    .arg(frameData.size());
                QString subErr = frameData.size() > 1514 ? "💡 提示: 帧长超过 1514 字节，请确认网卡已开启巨型帧" : "";
                setTxStatus(mainErr, subErr, "#ef4444", true);
            }
        }
    } else {
        // Normal payload or single file whole buffer
        QByteArray payload = (!m_datFileData.isEmpty()) ? m_datFileData : parsePayloadInput();
        QByteArray frameData = EthernetFrame::build(dstMac, srcMac, etherType, payload, padTo60);

        QString err;
        bool ok = m_driver->sendFrame(frameData, &err);
        if (!ok) {
            if (m_driver->openDevice(devName, m_chkPromisc->isChecked())) {
                ok = m_driver->sendFrame(frameData, &err);
            }
        }

        if (ok) {
            m_totalTxPackets++;
            m_totalTxBytes += frameData.size();
            m_loopSentCount++;

            int maxCount = m_spinLoopCount->value();
            if (maxCount > 0 && m_loopSentCount >= maxCount) {
                stopLoopSending();
                setTxStatus(QString("定时发送已完成指定 %1 次 (共发: %2 帧)")
                              .arg(m_loopSentCount).arg(m_totalTxPackets),
                            "", "#34d399");
            } else {
                setTxStatus(QString("定时发送中: 长度 %1 字节")
                              .arg(frameData.size()),
                            QString("[共发: %1 帧]").arg(m_totalTxPackets),
                            "#ffd700");
            }
        } else {
            stopLoopSending();
            if (static_cast<quint32>(frameData.size()) > maxFrameLength) {
                QString mainErr = QString("定时发送中断: 单帧超长 (%1 字节 > 网卡上限 %2 字节 / MTU %3)")
                                    .arg(frameData.size())
                                    .arg(maxFrameLength)
                                    .arg(currentMtu);
                QString subErr = "💡 建议: 请在 Windows 网卡属性开启「巨型帧 (Jumbo Frame)」";
                setTxStatus(mainErr, subErr, "#ef4444", true);
            } else {
                QString mainErr = QString("定时发送中断: %1 (帧长 %2 字节)")
                                    .arg(err.isEmpty() ? "底层驱动发送失败" : err)
                                    .arg(frameData.size());
                QString subErr = frameData.size() > 1514 ? "💡 提示: 帧长超过 1514 字节，请确认网卡已开启巨型帧" : "";
                setTxStatus(mainErr, subErr, "#ef4444", true);
            }
        }
    }
}

void MainWindow::onFillNicMac()
{
    int idx = m_comboAdapters->currentIndex();
    if (idx >= 0 && idx < m_interfaces.size()) {
        QString mac = m_interfaces[idx].macAddress;
        if (!mac.isEmpty()) {
            m_editSrcMac->setText(mac);
        }
    }
}

void MainWindow::onFillBroadcastMac()
{
    m_editDstMac->setText("FF:FF:FF:FF:FF:FF");
}

void MainWindow::onGeneratePayloadCounter()
{
    if (!m_datFileData.isEmpty()) {
        m_datFileData.clear();
        m_datFilePath.clear();
        m_datBanner->setVisible(false);
        m_editPayload->setReadOnly(false);
    }
    m_cachedHexBytes.clear();
    if (m_radioAsciiPayload && m_radioAsciiPayload->isChecked()) {
        m_asciiEditedByUser = true;
        m_editPayload->setPlainText("0123456789ABCDEFGHIJKLMNOPQRSTUV");
    } else {
        QByteArray bytes;
        for (int i = 0; i < 32; ++i) {
            bytes.append(static_cast<char>(i & 0xFF));
        }
        m_asciiEditedByUser = false;
        m_editPayload->setPlainText(bytes.toHex(' ').toUpper());
    }
}

void MainWindow::onGeneratePayloadRandom()
{
    if (!m_datFileData.isEmpty()) {
        m_datFileData.clear();
        m_datFilePath.clear();
        m_datBanner->setVisible(false);
        m_editPayload->setReadOnly(false);
    }
    m_cachedHexBytes.clear();
    if (m_radioAsciiPayload && m_radioAsciiPayload->isChecked()) {
        static const char kAsciiCharset[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
        const int charsetLen = sizeof(kAsciiCharset) - 1;
        QString out;
        out.reserve(64);
        for (int i = 0; i < 64; ++i) {
            out.append(QLatin1Char(kAsciiCharset[QRandomGenerator::global()->bounded(charsetLen)]));
        }
        m_asciiEditedByUser = true;
        m_editPayload->setPlainText(out);
    } else {
        QByteArray bytes;
        for (int i = 0; i < 64; ++i) {
            bytes.append(static_cast<char>(QRandomGenerator::global()->bounded(256)));
        }
        m_asciiEditedByUser = false;
        m_editPayload->setPlainText(bytes.toHex(' ').toUpper());
    }
}

void MainWindow::onStatsTimer()
{
    qint64 elapsedMs = m_statsElapsed.restart();
    if (elapsedMs <= 0) elapsedMs = 1000;

    quint64 rxPacketsDelta = (m_totalRxPackets >= m_lastRxPackets) ? (m_totalRxPackets - m_lastRxPackets) : 0;
    quint64 rxBytesDelta = (m_totalRxBytes >= m_lastRxBytes) ? (m_totalRxBytes - m_lastRxBytes) : 0;
    m_lastRxPackets = m_totalRxPackets;
    m_lastRxBytes = m_totalRxBytes;

    quint64 txPacketsDelta = (m_totalTxPackets >= m_lastTxPackets) ? (m_totalTxPackets - m_lastTxPackets) : 0;
    quint64 txBytesDelta = (m_totalTxBytes >= m_lastTxBytes) ? (m_totalTxBytes - m_lastTxBytes) : 0;
    m_lastTxPackets = m_totalTxPackets;
    m_lastTxBytes = m_totalTxBytes;

    double rxPps = (double)rxPacketsDelta * 1000.0 / elapsedMs;
    double rxKbps = ((double)rxBytesDelta * 1000.0 / elapsedMs) / 1024.0;

    double txPps = (double)txPacketsDelta * 1000.0 / elapsedMs;
    double txKbps = ((double)txBytesDelta * 1000.0 / elapsedMs) / 1024.0;

    m_statusRxStats->setText(QString("Rx: %1 帧 / %2 KB")
                                .arg(m_totalRxPackets)
                                .arg(m_totalRxBytes / 1024.0, 0, 'f', 1));

    m_statusTxStats->setText(QString("Tx: %1 帧 / %2 KB")
                                .arg(m_totalTxPackets)
                                .arg(m_totalTxBytes / 1024.0, 0, 'f', 1));

    m_statusRate->setText(QString("Rx速率: %1 KB/s (%2 pps) | Tx速率: %3 KB/s (%4 pps)")
                             .arg(rxKbps, 0, 'f', 1)
                             .arg((int)rxPps)
                             .arg(txKbps, 0, 'f', 1)
                             .arg((int)txPps));

    if (m_streamLogger && m_streamLogger->isLogging()) {
        quint64 p = 0, b = 0;
        m_streamLogger->getStats(p, b);
        if (m_statusLiveLog) {
            m_statusLiveLog->setText(QString("💾 实时已存: %1 帧 (%2 MB)")
                                        .arg(p)
                                        .arg(b / (1024.0 * 1024.0), 0, 'f', 2));
            m_statusLiveLog->setStyleSheet("color: #34d399; font-weight: bold; margin-right: 20px;");
        }
    }
}

void MainWindow::onToggleLiveSave()
{
    if (!m_streamLogger->isLogging()) {
        QString dirPath = m_editLiveDir ? m_editLiveDir->text().trimmed() : "";
        if (dirPath.isEmpty()) {
            dirPath = QDir::current().filePath("data");
            if (m_editLiveDir) m_editLiveDir->setText(dirPath);
        }

        QDir dir(dirPath);
        if (!dir.exists()) {
            if (!dir.mkpath(".")) {
                QMessageBox::critical(this, "错误", QString("无法创建目标文件夹:\n%1").arg(dirPath));
                return;
            }
        }

        // Filename format: yyyyMMdd-hhmmss.dat (e.g. 20260915-141300.dat)
        QString fileName = QString("%1.dat").arg(QDateTime::currentDateTime().toString("yyyyMMdd-hhmmss"));
        QString fullPath = dir.filePath(fileName);

        QString err;
        if (!m_streamLogger->startLogging(fullPath, LogFormat_PayloadDat, &err)) {
            QMessageBox::critical(this, "错误", QString("创建实时保存文件失败:\n%1").arg(err));
            return;
        }

        if (m_editLiveDir) m_editLiveDir->setEnabled(false);
        m_btnBrowseLiveDir->setEnabled(false);
        m_btnToggleLiveSave->setText(" 停止");
        m_btnToggleLiveSave->setObjectName("btnStop");
        m_btnToggleLiveSave->setStyle(m_btnToggleLiveSave->style());
        if (m_statusLiveLog) {
            m_statusLiveLog->setText(QString("💾 实时存盘中: 0 帧 (文件: %1)").arg(fileName));
            m_statusLiveLog->setStyleSheet("color: #34d399; font-weight: bold; margin-right: 20px;");
        }
        m_btnToggleLiveSave->setToolTip(QString("正在实时保存有效载荷至:\n%1\n点击停止").arg(fullPath));
    } else {
        m_streamLogger->stopLogging();
        if (m_editLiveDir) m_editLiveDir->setEnabled(true);
        m_btnBrowseLiveDir->setEnabled(true);
        m_btnToggleLiveSave->setText(" 保存");
        m_btnToggleLiveSave->setObjectName("btnActionPrimary");
        m_btnToggleLiveSave->setStyle(m_btnToggleLiveSave->style());
        m_btnToggleLiveSave->setToolTip("点击开启实时流式保存有效载荷数据（以 年月日-时分秒.dat 命名保存至所选文件夹）");
    }
}

void MainWindow::onBrowseLiveDir()
{
    QString currentDir = m_editLiveDir ? m_editLiveDir->text().trimmed() : "";
    if (currentDir.isEmpty() || !QDir(currentDir).exists()) {
        currentDir = QDir::current().filePath("data");
        QDir().mkpath(currentDir);
    }
    QString dir = QFileDialog::getExistingDirectory(this, "选择数据保存文件夹", currentDir, QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (!dir.isEmpty()) {
        if (m_editLiveDir) {
            m_editLiveDir->setText(dir);
            m_editLiveDir->setToolTip(QString("当前数据文件保存路径: %1").arg(dir));
        }
        m_btnBrowseLiveDir->setToolTip(QString("选择保存文件夹 (当前: %1)").arg(dir));
    }
}

void MainWindow::onLiveLogStopped(quint64 totalPackets, quint64 totalBytes)
{
    m_btnToggleLiveSave->setText(" 保存");
    m_btnToggleLiveSave->setObjectName("btnActionPrimary");
    m_btnToggleLiveSave->setStyle(m_btnToggleLiveSave->style());
    if (m_editLiveDir) m_editLiveDir->setEnabled(true);
    m_btnBrowseLiveDir->setEnabled(true);
    if (m_statusLiveLog) {
        m_statusLiveLog->setText(QString("💾 实时存盘已停止 (已存 %1 帧 / %2 MB)")
                                    .arg(totalPackets)
                                    .arg(totalBytes / (1024.0 * 1024.0), 0, 'f', 2));
        m_statusLiveLog->setStyleSheet("color: #94a3b8; font-weight: 500; margin-right: 20px;");
    }
}

void MainWindow::onLiveLogError(const QString &err)
{
    QMessageBox::warning(this, "保存警告", QString("实时写盘发生错误:\n%1").arg(err));
    if (m_statusLiveLog) {
        m_statusLiveLog->setText("💾 实时存盘出错");
        m_statusLiveLog->setStyleSheet("color: #ef4444; font-weight: bold; margin-right: 20px;");
    }
    m_btnToggleLiveSave->setText(" 保存");
    m_btnToggleLiveSave->setObjectName("btnActionPrimary");
    m_btnToggleLiveSave->setStyle(m_btnToggleLiveSave->style());
    if (m_editLiveDir) m_editLiveDir->setEnabled(true);
    m_btnBrowseLiveDir->setEnabled(true);
}

void MainWindow::applyTheme(AppTheme theme)
{
    m_currentTheme = theme;
    m_palette = getThemePalette(theme);

    QSettings settings;
    settings.setValue("ui/theme", themeToKey(theme));

    qApp->setStyleSheet(getThemeStyleSheet(theme));

    if (m_actThemeClassic) m_actThemeClassic->setChecked(theme == AppTheme::ClassicLight);
    if (m_actThemeDark)    m_actThemeDark->setChecked(theme == AppTheme::WiresharkDark);
    if (m_actThemeAzure)   m_actThemeAzure->setChecked(theme == AppTheme::AzureIndustrial);
    if (m_actThemeCompact) m_actThemeCompact->setChecked(theme == AppTheme::CompactNavy);

    if (m_hexViewer) {
        m_hexViewer->applyTheme(m_palette);
    }

    refreshThemeDynamicStyles();
    recolorAllPacketRows();
}

static QIcon makeTintedIcon(const QString &resPath, const QColor &color)
{
    QPixmap src = QIcon(resPath).pixmap(QSize(16, 16));
    if (src.isNull()) return QIcon(resPath);
    QPixmap dst(src.size());
    dst.setDevicePixelRatio(src.devicePixelRatio());
    dst.fill(Qt::transparent);
    QPainter p(&dst);
    p.drawPixmap(0, 0, src);
    p.setCompositionMode(QPainter::CompositionMode_SourceIn);
    p.fillRect(0, 0, dst.width(), dst.height(), color);
    p.end();
    return QIcon(dst);
}

void MainWindow::refreshThemeDynamicStyles()
{
    bool darkTopBar = m_palette.isDark || (m_currentTheme == AppTheme::CompactNavy);
    QColor topIconColor = darkTopBar ? QColor("#e2e8f0") : QColor("#334155");
    QColor savePcapIconColor = darkTopBar ? QColor("#7dd3fc") : QColor(m_palette.labelAccent);
    QColor bodyIconColor = m_palette.isDark ? QColor("#cbd5e1") : QColor("#334155");

    if (m_btnSavePcap) {
        m_btnSavePcap->setIcon(makeTintedIcon(":/resources/icons/save.svg", savePcapIconColor));
        m_btnSavePcap->setIconSize(QSize(16, 16));
    }
    if (m_btnBrowseLiveDir) {
        m_btnBrowseLiveDir->setIcon(makeTintedIcon(":/resources/icons/save.svg", topIconColor));
        m_btnBrowseLiveDir->setIconSize(QSize(16, 16));
    }
    if (m_btnToggleLiveSave) {
        m_btnToggleLiveSave->setIcon(makeTintedIcon(":/resources/icons/save.svg", topIconColor));
        m_btnToggleLiveSave->setIconSize(QSize(16, 16));
    }
    if (m_btnLoadDat) {
        m_btnLoadDat->setIcon(makeTintedIcon(":/resources/icons/export.svg", bodyIconColor));
        m_btnLoadDat->setIconSize(QSize(16, 16));
    }
    if (m_btnBcast) {
        m_btnBcast->setIcon(makeTintedIcon(":/resources/icons/broadcast.svg", m_palette.isDark ? QColor("#fbbf24") : QColor("#b45309")));
        m_btnBcast->setIconSize(QSize(16, 16));
    }

    if (m_lblAdapter) {
        QString adapterColor = (m_currentTheme == AppTheme::CompactNavy) ? "#38bdf8" : m_palette.labelAccent;
        m_lblAdapter->setStyleSheet(QString("font-weight: 700; color: %1;").arg(adapterColor));
    }
    if (m_lblProtoMode) m_lblProtoMode->setStyleSheet(QString("font-weight: 700; color: %1;").arg(m_palette.labelAccent));
    if (m_lblUdpMcastHint) m_lblUdpMcastHint->setStyleSheet(QString("color: %1; font-size: 11px;").arg(m_palette.labelMuted));
    if (m_lblDst)     m_lblDst->setStyleSheet(QString("font-weight: 600; color: %1;").arg(m_palette.labelDst));
    if (m_lblSrc)     m_lblSrc->setStyleSheet(QString("font-weight: 600; color: %1;").arg(m_palette.labelSrc));
    if (m_lblType)    m_lblType->setStyleSheet(QString("font-weight: 600; color: %1;").arg(m_palette.labelType));
    if (m_lblPayload) m_lblPayload->setStyleSheet(QString("font-weight: 600; color: %1;").arg(m_palette.labelPayload));

    if (m_datBanner) {
        m_datBanner->setStyleSheet(QString("background-color: %1; border: 1px solid %2; border-radius: 4px;")
                                       .arg(m_palette.datBannerBg, m_palette.datBannerBorder));
    }
    if (m_lblDatTag) {
        m_lblDatTag->setStyleSheet(QString("color: %1; font-weight: bold; font-size: 11px;").arg(m_palette.datBannerFg));
    }
    if (m_lblMaxRows) {
        m_lblMaxRows->setStyleSheet(QString("color: %1;").arg(m_palette.labelMuted));
    }
    if (m_lblFilterInfo) {
        m_lblFilterInfo->setStyleSheet(QString("color: %1; font-size: 11px;").arg(m_palette.labelMuted));
    }

    for (FilterRowWidget *row : m_filterRows) {
        if (row && row->lblTitle) {
            row->lblTitle->setStyleSheet(QString("color: %1; font-weight: bold;").arg(m_palette.labelAccent));
        }
    }

    if (m_statusDriver) {
        m_statusDriver->setStyleSheet(QString("color: %1; font-weight: bold; margin-right: 20px;").arg(m_palette.statusDriverFg));
    }
    if (m_statusRxStats) {
        m_statusRxStats->setStyleSheet(QString("color: %1; font-weight: 500; margin-right: 20px;").arg(m_palette.statusRxFg));
    }
    if (m_statusTxStats) {
        m_statusTxStats->setStyleSheet(QString("color: %1; font-weight: 500; margin-right: 20px;").arg(m_palette.statusTxFg));
    }
    if (m_statusLiveLog) {
        QString liveColor = (m_streamLogger && m_streamLogger->isLogging()) ? m_palette.statusLiveActiveFg : m_palette.statusLiveFg;
        m_statusLiveLog->setStyleSheet(QString("color: %1; font-weight: 500; margin-right: 20px;").arg(liveColor));
    }
    if (m_statusRate) {
        m_statusRate->setStyleSheet(QString("color: %1; font-weight: 600;").arg(m_palette.statusRateFg));
    }
}

void MainWindow::stylePacketRow(int row, const EthernetFrame &frame)
{
    if (!m_tablePackets || row < 0 || row >= m_tablePackets->rowCount()) return;

    QColor rowBg = m_palette.rowDefault;
    bool isBroadcast = (frame.dstMac == "FF:FF:FF:FF:FF:FF");
    if (frame.etherType == 0x88B5 || frame.etherType == 0x88B6) {
        rowBg = isBroadcast ? m_palette.rowBcast : m_palette.rowFpga;
    } else if (frame.etherType == 0x0806) {
        rowBg = m_palette.rowArp;
    } else if (frame.etherType == 0x88F7) {
        rowBg = m_palette.rowPtp;
    } else if (frame.etherType == 0x0800) {
        rowBg = m_palette.rowIpv4;
    } else if (isBroadcast) {
        rowBg = m_palette.rowBcast;
    }

    QBrush bgBrush(rowBg);
    for (int col = 0; col < m_tablePackets->columnCount(); ++col) {
        QTableWidgetItem *item = m_tablePackets->item(row, col);
        if (!item) continue;
        item->setBackground(bgBrush);
        if (col == 2) {
            item->setForeground(m_palette.macSrcFg);
        } else if (col == 3) {
            item->setForeground(isBroadcast ? m_palette.macBcastFg : m_palette.macDstFg);
        } else if (col == 4) {
            item->setForeground(m_palette.etherTypeFg);
        } else {
            item->setForeground(m_palette.rowFg);
        }
    }
}

void MainWindow::recolorAllPacketRows()
{
    if (!m_tablePackets || m_tablePackets->rowCount() == 0) return;

    QHash<int, const EthernetFrame*> frameByIdx;
    frameByIdx.reserve(m_allFrames.size());
    for (const EthernetFrame &f : m_allFrames) {
        frameByIdx.insert(f.index, &f);
    }

    m_tablePackets->setUpdatesEnabled(false);
    for (int row = 0; row < m_tablePackets->rowCount(); ++row) {
        QTableWidgetItem *idxItem = m_tablePackets->item(row, 0);
        if (!idxItem) continue;
        const EthernetFrame *f = frameByIdx.value(idxItem->text().toInt(), nullptr);
        if (f) {
            stylePacketRow(row, *f);
        }
    }
    m_tablePackets->setUpdatesEnabled(true);
}

void MainWindow::applyLayoutMode(LayoutMode mode)
{
    m_layoutMode = mode;

    QSettings settings;
    settings.setValue("ui/layout_v2", static_cast<int>(mode));

    if (m_actLayoutSplit) m_actLayoutSplit->setChecked(mode == LayoutMode::SplitLeftRight);
    if (m_actLayoutTab)   m_actLayoutTab->setChecked(mode == LayoutMode::Tabbed);

    if (!m_viewStack || !m_mainSplitter || !m_mainTabWidget || !m_txContainer || !m_rxContainer) {
        return;
    }

    if (mode == LayoutMode::SplitLeftRight) {
        // Remove from TabWidget if currently attached there
        while (m_mainTabWidget->count() > 0) {
            m_mainTabWidget->removeTab(0);
        }
        m_txContainer->setParent(m_mainSplitter);
        m_rxContainer->setParent(m_mainSplitter);
        m_mainSplitter->addWidget(m_txContainer);
        m_mainSplitter->addWidget(m_rxContainer);
        m_mainSplitter->setStretchFactor(0, 38);
        m_mainSplitter->setStretchFactor(1, 62);
        m_mainSplitter->setSizes({540, 860});
        m_txContainer->show();
        m_rxContainer->show();

        m_viewStack->setCurrentWidget(m_mainSplitter);
        if (m_topBarLeftWidget) {
            int leftW = m_txContainer->width();
            m_topBarLeftWidget->setMinimumWidth(360);
            m_topBarLeftWidget->setFixedWidth(leftW > 300 ? leftW : 540);
        }
    } else {
        // Switch to 2-Tab mode: 报文捕获 & MAC层数据发送
        m_rxContainer->setParent(m_mainTabWidget);
        m_txContainer->setParent(m_mainTabWidget);
        m_mainTabWidget->clear();
        m_mainTabWidget->addTab(m_rxContainer, trUi("报文捕获", "Capture"));
        m_mainTabWidget->addTab(m_txContainer, trUi("数据发送", "Transmit"));
        m_mainTabWidget->setCurrentIndex(0);
        m_rxContainer->show();
        m_txContainer->show();

        m_viewStack->setCurrentWidget(m_mainTabWidget);
        if (m_topBarLeftWidget) {
            m_topBarLeftWidget->setMinimumWidth(280);
            m_topBarLeftWidget->setMaximumWidth(QWIDGETSIZE_MAX);
        }
    }
}

void MainWindow::openHelpDialog(int initialTab)
{
    QString driverSummary = m_statusDriver ? m_statusDriver->text().trimmed() : QString();
    HelpDialog dlg(m_palette, driverSummary, m_lang, this);
    dlg.selectTab(initialTab);
    dlg.exec();
}

void MainWindow::applyLanguage(AppLang lang)
{
    m_lang = lang;
    QSettings settings;
    settings.setValue("ui/lang", lang == AppLang::EnUS ? "en_US" : "zh_CN");

    if (m_actLangZh) m_actLangZh->setChecked(lang == AppLang::ZhCN);
    if (m_actLangEn) m_actLangEn->setChecked(lang == AppLang::EnUS);

    setWindowTitle(trUi("MAC层数据收发系统", "MacMonitor - MAC Layer Network Analyzer"));

    // Menu bar
    if (m_menuFile) m_menuFile->setTitle(trUi("文件(&F)", "&File"));
    if (m_actSavePcap) m_actSavePcap->setText(trUi("保存捕获为 PCAP...", "Save Capture as PCAP..."));
    if (m_actSavePayload) m_actSavePayload->setText(trUi("导出有效载荷数据...", "Export Payload Data..."));
    if (m_actExportCsv) m_actExportCsv->setText(trUi("导出报文列表为 CSV...", "Export Packet List as CSV..."));
    if (m_actExit) m_actExit->setText(trUi("退出(&X)", "E&xit"));

    if (m_menuCapture) m_menuCapture->setTitle(trUi("捕获(&C)", "&Capture"));
    if (m_actStartStop) m_actStartStop->setText(trUi("启动 / 停止监听", "Start / Stop Capture"));
    if (m_actRefreshNic) m_actRefreshNic->setText(trUi("刷新系统网卡列表", "Refresh Network Interfaces"));
    if (m_actClearPkts) m_actClearPkts->setText(trUi("清空当前报文列表", "Clear Packet List"));

    if (m_menuView) m_menuView->setTitle(trUi("视图(&V)", "&View"));
    if (m_menuTheme) m_menuTheme->setTitle(trUi("界面风格 (Wireshark 主题)", "Theme (Wireshark Style)"));
    if (m_actThemeClassic) m_actThemeClassic->setText(trUi("风格 A · 经典 Wireshark 亮白", "Style A · Classic Wireshark Light"));
    if (m_actThemeDark) m_actThemeDark->setText(trUi("风格 B · Wireshark 4 暗黑工程", "Style B · Wireshark 4 Dark"));
    if (m_actThemeAzure) m_actThemeAzure->setText(trUi("风格 C · 工业清爽蓝灰", "Style C · Azure Industrial"));
    if (m_actThemeCompact) m_actThemeCompact->setText(trUi("风格 D · 深蓝顶栏高密度版", "Style D · Compact Navy"));

    if (m_menuLayout) m_menuLayout->setTitle(trUi("页面布局模式", "Layout Mode"));
    if (m_actLayoutTab) m_actLayoutTab->setText(trUi("标签模式", "Tabbed Mode"));
    if (m_actLayoutSplit) m_actLayoutSplit->setText(trUi("分栏模式", "Split Mode"));

    if (m_menuHelp) m_menuHelp->setTitle(trUi("帮助与关于(&H)", "&Help"));
    if (m_actContact) m_actContact->setText(trUi("👤 作者联系方式...", "👤 Author Contact..."));
    if (m_actDonate) m_actDonate->setText(trUi("☕ 赞赏支持...", "☕ Support / Donate..."));
    if (m_actAbout) m_actAbout->setText(trUi("ℹ️ 关于", "ℹ️ About"));

    // Top bar
    if (m_lblAdapter) m_lblAdapter->setText(trUi("网卡选择:", "Interface:"));
    if (m_btnRefresh) m_btnRefresh->setText(trUi(" 刷新", " Refresh"));
    if (m_chkPromisc) m_chkPromisc->setText(trUi("混杂模式", "Promiscuous"));
    if (m_btnStartStop) {
        bool running = m_driver && m_driver->isCapturing();
        m_btnStartStop->setText(running ? trUi(" 停止监听", " Stop") : trUi(" 启动监听", " Start"));
    }
    if (m_btnSavePcap) m_btnSavePcap->setText(trUi(" 保存 PCAP", " Save PCAP"));
    if (m_btnBrowseLiveDir) m_btnBrowseLiveDir->setText(trUi(" 浏览...", " Browse"));
    if (m_btnToggleLiveSave) {
        bool logging = m_streamLogger && m_streamLogger->isLogging();
        m_btnToggleLiveSave->setText(logging ? trUi(" 停止", " Stop") : trUi(" 保存", " Record"));
    }

    // Tabs (if in Tabbed mode)
    if (m_mainTabWidget && m_mainTabWidget->count() >= 2) {
        m_mainTabWidget->setTabText(0, trUi("报文捕获", "Capture"));
        m_mainTabWidget->setTabText(1, trUi("数据发送", "Transmit"));
    }

    // Rx Panel headers & controls
    if (m_lblMaxRows) m_lblMaxRows->setText(trUi("上限:", "Max:"));
    if (m_chkAutoScroll) m_chkAutoScroll->setText(trUi("自动滚屏", "Auto Scroll"));
    if (m_btnClearRx) m_btnClearRx->setText(trUi(" 清空", " Clear"));
    if (m_tablePackets) {
        m_tablePackets->setHorizontalHeaderLabels(
            lang == AppLang::EnUS
                ? QStringList{"No.", "Time", "Source MAC", "Destination MAC", "Protocol", "Len", "Info"}
                : QStringList{"序号", "时间戳", "源 MAC 地址", "目的 MAC 地址", "协议", "长度", "信息摘要 (Info)"});
    }
    if (m_treeDetails) {
        m_treeDetails->setHeaderLabels(
            lang == AppLang::EnUS
                ? QStringList{"Protocol Field", "Value / Description"}
                : QStringList{"协议字段 / 名称", "解析数值与描述"});
    }
    for (int i = 0; i < m_filterRows.size(); ++i) {
        FilterRowWidget *row = m_filterRows[i];
        if (!row) continue;
        if (row->lblTitle) {
            row->lblTitle->setText(m_filterRows.size() == 1
                                       ? trUi("过滤模版:", "Filter:")
                                       : trUi(QString("过滤选项 %1:").arg(i + 1), QString("Filter %1:").arg(i + 1)));
        }
        if (row->comboTemplate) {
            populateFilterTemplateCombo(row->comboTemplate);
            onFilterRowTemplateChanged(row, row->comboTemplate->currentIndex());
        }
    }

    // Combo boxes in Tx panel (Protocol, EtherType, ARP Op)
    if (m_comboTxProto) {
        int cur = m_comboTxProto->currentIndex();
        m_comboTxProto->blockSignals(true);
        m_comboTxProto->setItemText(0, trUi("原始 MAC 帧 (Raw L2)", "Raw MAC Frame (L2)"));
        m_comboTxProto->setItemText(1, trUi("UDP / IPv4 (自动校验和)", "UDP / IPv4 (Auto Checksum)"));
        m_comboTxProto->setItemText(2, trUi("组播 UDP (自动映射 MAC)", "Multicast UDP (Auto MAC)"));
        m_comboTxProto->setItemText(3, trUi("TCP / IPv4 (标志位/校验和)", "TCP / IPv4 (Flags / Checksum)"));
        m_comboTxProto->setItemText(4, trUi("ARP (请求 / 应答帧)", "ARP (Request / Reply)"));
        m_comboTxProto->setCurrentIndex(cur);
        m_comboTxProto->blockSignals(false);
    }
    if (m_comboEtherType && m_comboEtherType->count() >= 8) {
        int cur = m_comboEtherType->currentIndex();
        m_comboEtherType->blockSignals(true);
        m_comboEtherType->setItemText(0, "0x0800 (IPv4)");
        m_comboEtherType->setItemText(1, trUi("0x88B5 (自定义/实验协议 1)", "0x88B5 (Local Experimental 1)"));
        m_comboEtherType->setItemText(2, trUi("0x88B6 (自定义/实验协议 2)", "0x88B6 (Local Experimental 2)"));
        m_comboEtherType->setItemText(3, "0x0806 (ARP)");
        m_comboEtherType->setItemText(4, trUi("0x88F7 (PTP / IEEE 1588 时钟)", "0x88F7 (PTP / IEEE 1588)"));
        m_comboEtherType->setItemText(5, "0x86DD (IPv6)");
        m_comboEtherType->setItemText(6, "0x88E5 (MACsec)");
        m_comboEtherType->setItemText(7, "0x88CC (LLDP)");
        if (cur >= 0) m_comboEtherType->setCurrentIndex(cur);
        m_comboEtherType->blockSignals(false);
    }
    if (m_comboArpOp && m_comboArpOp->count() >= 2) {
        m_comboArpOp->setItemText(0, trUi("1 - ARP 请求 (Request)", "1 - ARP Request"));
        m_comboArpOp->setItemText(1, trUi("2 - ARP 应答 (Reply)", "2 - ARP Reply"));
    }

    // Translate sub-labels inside m_txProtoStack (UDP / TCP / ARP)
    if (m_txProtoStack) {
        for (QLabel *lbl : m_txProtoStack->findChildren<QLabel*>()) {
            QString t = lbl->text();
            if (t == "源 IP:" || t == "Src IP:") lbl->setText(trUi("源 IP:", "Src IP:"));
            else if (t == "目的 IP:" || t == "Dst IP:") lbl->setText(trUi("目的 IP:", "Dst IP:"));
            else if (t == "端口 / TTL:" || t == "Port / TTL:") lbl->setText(trUi("端口 / TTL:", "Port / TTL:"));
            else if (t == "端口 / 序号:" || t == "Port / Seq:") lbl->setText(trUi("端口 / 序号:", "Port / Seq:"));
            else if (t == "TCP 标志位:" || t == "TCP Flags:") lbl->setText(trUi("TCP 标志位:", "TCP Flags:"));
            else if (t == "ARP 操作:" || t == "ARP Op:") lbl->setText(trUi("ARP 操作:", "ARP Op:"));
            else if (t == "目标 MAC:" || t == "Target MAC:") lbl->setText(trUi("目标 MAC:", "Target MAC:"));
            else if (t == "发送端 IP:" || t == "Sender IP:") lbl->setText(trUi("发送端 IP:", "Sender IP:"));
            else if (t == "目标 IP:" || t == "Target IP:") lbl->setText(trUi("目标 IP:", "Target IP:"));
        }
    }

    // SpinBox suffixes, file controls, HexViewer hint
    if (m_spinMaxDisplayRows) m_spinMaxDisplayRows->setSuffix(trUi(" 帧", " pkts"));
    if (m_spinDatChunkSize) m_spinDatChunkSize->setSuffix(trUi(" B/帧", " B/pkt"));
    if (m_editLiveDir) m_editLiveDir->setPlaceholderText(trUi("文件保存路径...", "Save folder path..."));
    if (m_lblDatTag) m_lblDatTag->setText(trUi("📦 文件发送模式:", "📦 File Tx Mode:"));
    if (m_chkDatFragment) m_chkDatFragment->setText(trUi("分片发送", "Fragment"));
    if (m_btnClearDat) m_btnClearDat->setText(trUi(" ✕ 取消文件", " ✕ Clear"));
    if (m_lblFilterInfo && m_tablePackets) {
        m_lblFilterInfo->setText(trUi(
            QString("当前显示: %1 / %2 帧").arg(m_tablePackets->rowCount()).arg(m_allFrames.size()),
            QString("Displayed: %1 / %2 frames").arg(m_tablePackets->rowCount()).arg(m_allFrames.size())));
    }
    if (m_hexViewer) {
        m_hexViewer->setLanguage(lang);
    }

    // Reformat adapter dropdown items and status bar labels in current language
    if (m_comboAdapters && !m_interfaces.isEmpty()) {
        int curIdx = m_comboAdapters->currentIndex();
        m_comboAdapters->blockSignals(true);
        for (int i = 0; i < m_interfaces.size() && i < m_comboAdapters->count(); ++i) {
            const NetInterfaceInfo &info = m_interfaces[i];
            QString shownName = info.friendlyName.isEmpty() ? info.name : info.friendlyName;
            if (m_lang == AppLang::EnUS) {
                shownName.replace("以太网", "Ethernet");
                shownName.replace("本地连接", "Local Area Connection");
            }
            QString mtuStr;
            if (info.mtu > 1500) {
                mtuStr = trUi(QString("[MTU: %1 巨型帧]").arg(info.mtu), QString("[MTU: %1 Jumbo]").arg(info.mtu));
            } else if (info.mtu > 0) {
                mtuStr = QString("[MTU: %1]").arg(info.mtu);
            }
            QString text = QString("[%1] %2 (%3) %4 - MAC: %5")
                               .arg(i + 1)
                               .arg(shownName)
                               .arg(info.ipAddress.isEmpty() ? trUi("未配置IP", "No IP") : info.ipAddress)
                               .arg(mtuStr)
                               .arg(info.macAddress.isEmpty() ? trUi("未知MAC", "Unknown MAC") : info.macAddress);
            m_comboAdapters->setItemText(i, text.simplified());
        }
        if (curIdx >= 0) m_comboAdapters->setCurrentIndex(curIdx);
        m_comboAdapters->blockSignals(false);
    }
    if (m_statusDriver && m_driver) {
        if (!m_driver->isDriverLoaded()) {
            m_statusDriver->setText(trUi("驱动状态: Npcap 驱动未找到！", "Driver: Npcap not found!"));
        } else if (m_driver->isCapturing()) {
            m_statusDriver->setText(trUi(" 状态: 正在监听", " Status: Capturing"));
        } else {
            m_statusDriver->setText(trUi(
                QString("驱动状态: Npcap 正常 (发现 %1 个可用网卡)").arg(m_interfaces.size()),
                QString("Driver: Npcap Ready (%1 interfaces)").arg(m_interfaces.size())));
        }
    }
    if (m_statusLiveLog && (!m_streamLogger || !m_streamLogger->isLogging())) {
        m_statusLiveLog->setText(trUi("💾 实时存盘: 未开启", "💾 Live Record: Off"));
    }

    // Tx Panel labels & buttons
    if (m_lblProtoMode) m_lblProtoMode->setText(trUi("发送协议 (Proto):", "Protocol:"));
    if (m_lblDst) m_lblDst->setText(trUi("目的 MAC (Dst):", "Dst MAC:"));
    if (m_lblSrc) m_lblSrc->setText(trUi("源 MAC (Src):", "Src MAC:"));
    if (m_lblType) m_lblType->setText(trUi("以太网类型 (Type):", "EtherType:"));
    if (m_lblPayload) m_lblPayload->setText(trUi("载荷数据 (Payload):", "Payload:"));
    if (m_btnBcast) m_btnBcast->setText(trUi(" 广播", " Broadcast"));
    if (m_btnNicMac) m_btnNicMac->setText(trUi(" 填网卡MAC", " NIC MAC"));
    if (m_radioHexPayload) m_radioHexPayload->setText(trUi("HEX 模式", "HEX"));
    if (m_radioAsciiPayload) m_radioAsciiPayload->setText(trUi("ASCII 文本", "ASCII"));
    if (m_btnLoadDat) m_btnLoadDat->setText(trUi(" 加载文件", " Load File"));
    if (m_btnGenCounter) m_btnGenCounter->setText(trUi(" 递增序号", " Counter"));
    if (m_btnGenRandom) m_btnGenRandom->setText(trUi(" 随机 64B", " Random 64B"));
    if (m_btnClearPayload) m_btnClearPayload->setText(trUi(" 清空", " Clear"));
    if (m_chkPadTo60) m_chkPadTo60->setText(trUi("自动补齐至 60/64 字节 (最小帧长)", "Auto-pad to 60/64 bytes"));
    if (m_chkLoopSend) m_chkLoopSend->setText(trUi("定时循环发送", "Loop Send"));
    if (m_lblInterval) m_lblInterval->setText(trUi("间隔 (ms):", "Interval (ms):"));
    if (m_lblLoopCount) m_lblLoopCount->setText(trUi("发送次数 (0=无限):", "Count (0=Inf):"));
    if (m_btnSend) {
        bool looping = m_loopSendTimer && m_loopSendTimer->isActive();
        m_btnSend->setText(looping ? trUi(" 停止", " Stop") : trUi(" 发送", " Send"));
    }
    if (m_btnResetTxCount) m_btnResetTxCount->setText(trUi(" 计数清零", " Reset"));
}

void MainWindow::onTxProtocolChanged(int index)
{
    if (!m_txProtoStack) return;

    QList<int> prevSplitSizes;
    if (m_layoutMode == LayoutMode::SplitLeftRight && m_mainSplitter) {
        prevSplitSizes = m_mainSplitter->sizes();
    }

    if (index == 0) {
        // Raw MAC
        m_txProtoStack->setCurrentIndex(0);
        m_txProtoStack->setVisible(false);
        m_comboEtherType->setEnabled(true);
    } else if (index == 1) {
        // UDP / IPv4
        m_txProtoStack->setCurrentIndex(1);
        m_txProtoStack->setVisible(true);
        m_comboEtherType->setCurrentIndex(0); // 0x0800 (IPv4)
        m_comboEtherType->setEnabled(false);
        if (m_spinUdpTtl) m_spinUdpTtl->setValue(64);
        if (m_lblUdpMcastHint) m_lblUdpMcastHint->setText("");
    } else if (index == 2) {
        // Multicast UDP
        m_txProtoStack->setCurrentIndex(1);
        m_txProtoStack->setVisible(true);
        m_comboEtherType->setCurrentIndex(0); // 0x0800 (IPv4)
        m_comboEtherType->setEnabled(false);
        if (m_spinUdpTtl) m_spinUdpTtl->setValue(1);
        if (m_editUdpDstIp) {
            QString cur = m_editUdpDstIp->text().trimmed();
            uchar ip[4] = {0};
            if (!EthernetFrame::parseIpv4(cur, ip) || ip[0] < 224 || ip[0] > 239) {
                m_editUdpDstIp->setText("224.0.0.100");
            }
            QString mcastMac = EthernetFrame::multicastIpToMac(m_editUdpDstIp->text());
            m_editDstMac->setText(mcastMac);
            if (m_lblUdpMcastHint) {
                m_lblUdpMcastHint->setText(QString("组播MAC: %1").arg(mcastMac));
            }
        }
    } else if (index == 3) {
        // TCP / IPv4
        m_txProtoStack->setCurrentIndex(2);
        m_txProtoStack->setVisible(true);
        m_comboEtherType->setCurrentIndex(0); // 0x0800 (IPv4)
        m_comboEtherType->setEnabled(false);
    } else if (index == 4) {
        // ARP
        m_txProtoStack->setCurrentIndex(3);
        m_txProtoStack->setVisible(true);
        m_comboEtherType->setCurrentIndex(3); // 0x0806 (ARP)
        m_comboEtherType->setEnabled(false);
        m_editDstMac->setText("FF:FF:FF:FF:FF:FF");
    }

    // Lock left/right splitter proportion in Split mode so protocol switch never squeezes right Rx pane!
    if (m_layoutMode == LayoutMode::SplitLeftRight && m_mainSplitter && prevSplitSizes.size() == 2 && prevSplitSizes[0] > 0) {
        m_mainSplitter->setSizes(prevSplitSizes);
    }
}

QByteArray MainWindow::buildTxFrame(const QByteArray &appPayload) const
{
    QString dstMac = m_editDstMac->text().trimmed();
    QString srcMac = m_editSrcMac->text().trimmed();
    bool padTo60 = m_chkPadTo60->isChecked();
    int protoIdx = m_comboTxProto ? m_comboTxProto->currentIndex() : 0;

    if (protoIdx == 1 || protoIdx == 2) {
        // UDP / IPv4 or Multicast UDP
        QString srcIp = m_editUdpSrcIp ? m_editUdpSrcIp->text().trimmed() : "192.168.1.100";
        QString dstIp = m_editUdpDstIp ? m_editUdpDstIp->text().trimmed() : "192.168.1.255";
        quint16 sPort = m_spinUdpSrcPort ? static_cast<quint16>(m_spinUdpSrcPort->value()) : 5000;
        quint16 dPort = m_spinUdpDstPort ? static_cast<quint16>(m_spinUdpDstPort->value()) : 5001;
        quint8 ttl = m_spinUdpTtl ? static_cast<quint8>(m_spinUdpTtl->value()) : 64;
        return EthernetFrame::buildIpv4Udp(dstMac, srcMac, srcIp, dstIp, sPort, dPort, appPayload, ttl, padTo60);
    }
    if (protoIdx == 3) {
        // TCP / IPv4
        QString srcIp = m_editTcpSrcIp ? m_editTcpSrcIp->text().trimmed() : "192.168.1.100";
        QString dstIp = m_editTcpDstIp ? m_editTcpDstIp->text().trimmed() : "192.168.1.1";
        quint16 sPort = m_spinTcpSrcPort ? static_cast<quint16>(m_spinTcpSrcPort->value()) : 12345;
        quint16 dPort = m_spinTcpDstPort ? static_cast<quint16>(m_spinTcpDstPort->value()) : 80;
        quint32 seq = m_spinTcpSeq ? static_cast<quint32>(m_spinTcpSeq->value()) : 1;
        quint32 ack = m_spinTcpAck ? static_cast<quint32>(m_spinTcpAck->value()) : 0;
        quint8 flags = 0;
        if (m_chkTcpFin && m_chkTcpFin->isChecked()) flags |= 0x01;
        if (m_chkTcpSyn && m_chkTcpSyn->isChecked()) flags |= 0x02;
        if (m_chkTcpRst && m_chkTcpRst->isChecked()) flags |= 0x04;
        if (m_chkTcpPsh && m_chkTcpPsh->isChecked()) flags |= 0x08;
        if (m_chkTcpAck && m_chkTcpAck->isChecked()) flags |= 0x10;
        return EthernetFrame::buildIpv4Tcp(dstMac, srcMac, srcIp, dstIp, sPort, dPort, seq, ack, flags, 65535, appPayload, 64, padTo60);
    }
    if (protoIdx == 4) {
        // ARP
        quint16 opCode = m_comboArpOp ? static_cast<quint16>(m_comboArpOp->currentData().toUInt()) : 1;
        QString senderIp = m_editArpSenderIp ? m_editArpSenderIp->text().trimmed() : "192.168.1.100";
        QString targetIp = m_editArpTargetIp ? m_editArpTargetIp->text().trimmed() : "192.168.1.1";
        QString targetMac = m_editArpTargetMac ? m_editArpTargetMac->text().trimmed() : "00:00:00:00:00:00";
        return EthernetFrame::buildArp(dstMac, srcMac, opCode, srcMac, senderIp, targetMac, targetIp, padTo60);
    }

    // Raw MAC Frame
    QString typeText = m_comboEtherType->currentText().trimmed();
    quint16 etherType = 0x88B5;
    if (typeText.startsWith("0x", Qt::CaseInsensitive)) {
        QString hexSub = typeText.mid(2, 4);
        bool ok = false;
        quint16 val = hexSub.toUShort(&ok, 16);
        if (ok) etherType = val;
    } else {
        bool ok = false;
        quint16 val = typeText.toUShort(&ok, 16);
        if (ok) etherType = val;
    }
    return EthernetFrame::build(dstMac, srcMac, etherType, appPayload, padTo60);
}

void MainWindow::onPayloadModeChanged(bool asciiMode)
{
    if (!m_editPayload || !m_datFileData.isEmpty()) {
        return;
    }

    QString curText = m_editPayload->toPlainText();

    if (asciiMode) {
        // Switching HEX -> ASCII
        m_editPayload->setPlaceholderText("请输入 ASCII 文本载荷，例如: Hello MacMonitor 12345...");
        QString clean = curText;
        clean.remove(' ').remove('\n').remove('\r').remove('\t').remove(':').remove('-');
        QByteArray raw = QByteArray::fromHex(clean.toLatin1());
        m_cachedHexBytes = raw;

        QString asciiOut;
        asciiOut.reserve(raw.size());
        bool hasNonPrintable = false;
        for (int i = 0; i < raw.size(); ++i) {
            uchar c = static_cast<uchar>(raw.at(i));
            if ((c >= 32 && c <= 126) || c == '\r' || c == '\n' || c == '\t') {
                asciiOut.append(QChar(c));
            } else {
                asciiOut.append('.');
                hasNonPrintable = true;
            }
        }
        if (!hasNonPrintable) {
            asciiOut = QString::fromUtf8(raw);
        }

        m_editPayload->blockSignals(true);
        m_editPayload->setPlainText(asciiOut);
        m_editPayload->blockSignals(false);
        m_asciiEditedByUser = false;
    } else {
        // Switching ASCII -> HEX
        m_editPayload->setPlaceholderText("请输入载荷数据 (HEX 模式支持空格或连续字符，如: 01 02 03 04 55 AA BB CC ...)");
        QByteArray raw;
        if (!m_asciiEditedByUser && !m_cachedHexBytes.isEmpty()) {
            raw = m_cachedHexBytes;
        } else {
            raw = curText.toUtf8();
        }
        m_cachedHexBytes.clear();
        m_asciiEditedByUser = false;

        QStringList lines;
        for (int i = 0; i < raw.size(); i += 16) {
            lines << raw.mid(i, 16).toHex(' ').toUpper();
        }
        m_editPayload->blockSignals(true);
        m_editPayload->setPlainText(lines.join("\n"));
        m_editPayload->blockSignals(false);
    }
}


