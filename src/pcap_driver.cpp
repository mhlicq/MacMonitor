// Copyright (C) 2026 mhlicq <mhlicq@163.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "pcap_driver.h"
#include <QDebug>
#include <QDateTime>
#include <QDir>
#include <QHostAddress>
#include <QProcessEnvironment>

#ifdef Q_OS_WIN
#include <winsock2.h>
#include <windows.h>
#include <iphlpapi.h>
#endif



// Libpcap raw types
struct pcap_timeval {
    long tv_sec;
    long tv_usec;
};

struct pcap_pkthdr {
    struct pcap_timeval ts;
    quint32 caplen;
    quint32 len;
};

struct pcap_addr {
    struct pcap_addr *next;
    struct sockaddr *addr;
    struct sockaddr *netmask;
    struct sockaddr *broadaddr;
    struct sockaddr *dstaddr;
};

struct pcap_if {
    struct pcap_if *next;
    char *name;
    char *description;
    struct pcap_addr *addresses;
    quint32 flags;
};
typedef struct pcap_if pcap_if_t;

// Function pointers to wpcap.dll
typedef int (*pcap_findalldevs_fn)(pcap_if_t **, char *);
typedef void (*pcap_freealldevs_fn)(pcap_if_t *);
typedef pcap_t *(*pcap_open_live_fn)(const char *, int, int, int, char *);
typedef void (*pcap_close_fn)(pcap_t *);
typedef int (*pcap_next_ex_fn)(pcap_t *, struct pcap_pkthdr **, const uchar **);
typedef int (*pcap_sendpacket_fn)(pcap_t *, const uchar *, int);
typedef char *(*pcap_geterr_fn)(pcap_t *);
typedef int (*pcap_setmintocopy_fn)(pcap_t *, int);

static pcap_findalldevs_fn fp_findalldevs = nullptr;
static pcap_freealldevs_fn fp_freealldevs = nullptr;
static pcap_open_live_fn   fp_open_live   = nullptr;
static pcap_close_fn       fp_close       = nullptr;
static pcap_next_ex_fn     fp_next_ex     = nullptr;
static pcap_sendpacket_fn  fp_sendpacket  = nullptr;
static pcap_geterr_fn      fp_geterr      = nullptr;
static pcap_setmintocopy_fn fp_setmintocopy = nullptr;

// ==========================================
// CaptureWorker Implementation
// ==========================================
CaptureWorker::CaptureWorker(pcap_t *handle, QObject *parent)
    : QThread(parent)
    , m_handle(handle)
    , m_running(false)
{
}

CaptureWorker::~CaptureWorker()
{
    stop();
}

void CaptureWorker::stop()
{
    {
        QMutexLocker locker(&m_mutex);
        m_running = false;
    }
    requestInterruption();
    wait(500);
}

void CaptureWorker::run()
{
    m_running = true;
    struct pcap_pkthdr *header = nullptr;
    const uchar *pkt_data = nullptr;

    while (m_running && !isInterruptionRequested()) {
        if (!fp_next_ex || !m_handle) {
            break;
        }

        int res = fp_next_ex(m_handle, &header, &pkt_data);
        if (res == 1) { // Packet successfully read
            if (header && pkt_data && header->caplen > 0) {
                QByteArray data(reinterpret_cast<const char*>(pkt_data), static_cast<int>(header->caplen));
                emit frameCaptured(data, header->ts.tv_sec, header->ts.tv_usec);
            }
        } else if (res == 0) {
            // Timeout elapsed, loop and check running flag
            msleep(1);
        } else if (res == -1) {
            // Error occurred
            QString err = fp_geterr ? QString::fromLatin1(fp_geterr(m_handle)) : "Unknown capture error";
            emit captureError(err);
            break;
        } else if (res == -2) {
            // EOF reached (in case of savefile)
            break;
        }
    }
    m_running = false;
}

// ==========================================
// PcapDriver Implementation
// ==========================================
PcapDriver::PcapDriver(QObject *parent)
    : QObject(parent)
    , m_isLoaded(false)
    , m_pcapHandle(nullptr)
    , m_worker(nullptr)
{
    loadPcapLibrary();
}

PcapDriver::~PcapDriver()
{
    closeDevice();
    if (m_pcapLib.isLoaded()) {
        m_pcapLib.unload();
    }
}

bool PcapDriver::isDriverLoaded() const
{
    return m_isLoaded;
}

QString PcapDriver::driverError() const
{
    return m_loadError;
}

bool PcapDriver::loadPcapLibrary()
{
    QStringList searchPaths;
    searchPaths << "wpcap.dll"
                << "C:\\Windows\\System32\\Npcap\\wpcap.dll"
                << "C:\\Windows\\System32\\wpcap.dll"
                << "C:\\Program Files\\Npcap\\wpcap.dll";

    bool loaded = false;
    for (const QString &path : searchPaths) {
        m_pcapLib.setFileName(path);
        if (m_pcapLib.load()) {
            loaded = true;
            break;
        }
    }

    if (!loaded) {
        m_isLoaded = false;
        m_loadError = "未检测到 Npcap 或 WinPcap 驱动库 (wpcap.dll)！\n请确保已安装 Npcap (推荐勾选 'WinPcap API-compatible mode')。";
        return false;
    }

    fp_findalldevs = reinterpret_cast<pcap_findalldevs_fn>(m_pcapLib.resolve("pcap_findalldevs"));
    fp_freealldevs = reinterpret_cast<pcap_freealldevs_fn>(m_pcapLib.resolve("pcap_freealldevs"));
    fp_open_live   = reinterpret_cast<pcap_open_live_fn>(m_pcapLib.resolve("pcap_open_live"));
    fp_close       = reinterpret_cast<pcap_close_fn>(m_pcapLib.resolve("pcap_close"));
    fp_next_ex     = reinterpret_cast<pcap_next_ex_fn>(m_pcapLib.resolve("pcap_next_ex"));
    fp_sendpacket  = reinterpret_cast<pcap_sendpacket_fn>(m_pcapLib.resolve("pcap_sendpacket"));
    fp_geterr      = reinterpret_cast<pcap_geterr_fn>(m_pcapLib.resolve("pcap_geterr"));
    fp_setmintocopy = reinterpret_cast<pcap_setmintocopy_fn>(m_pcapLib.resolve("pcap_setmintocopy"));

    if (!fp_findalldevs || !fp_open_live || !fp_close || !fp_next_ex || !fp_sendpacket) {
        m_isLoaded = false;
        m_loadError = "wpcap.dll 加载成功，但缺少核心二层 API 接口！";
        m_pcapLib.unload();
        return false;
    }

    m_isLoaded = true;
    m_loadError.clear();
    return true;
}

void PcapDriver::queryWin32AdapterInfo(QList<NetInterfaceInfo> &ifList)
{
#ifdef Q_OS_WIN
    ULONG flags = GAA_FLAG_INCLUDE_PREFIX | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER;
    ULONG outBufLen = 15000;
    PIP_ADAPTER_ADDRESSES pAddresses = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(malloc(outBufLen));

    if (pAddresses == nullptr) return;

    DWORD dwRetVal = GetAdaptersAddresses(AF_UNSPEC, flags, nullptr, pAddresses, &outBufLen);
    if (dwRetVal == ERROR_BUFFER_OVERFLOW) {
        free(pAddresses);
        pAddresses = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(malloc(outBufLen));
        if (pAddresses == nullptr) return;
        dwRetVal = GetAdaptersAddresses(AF_UNSPEC, flags, nullptr, pAddresses, &outBufLen);
    }

    if (dwRetVal == NO_ERROR) {
        PIP_ADAPTER_ADDRESSES pCurrAddresses = pAddresses;
        while (pCurrAddresses) {
            QString adapterName = QString::fromLatin1(pCurrAddresses->AdapterName);
            QString friendlyName = QString::fromWCharArray(pCurrAddresses->FriendlyName);
            QString description = QString::fromWCharArray(pCurrAddresses->Description);

            QString macStr;
            if (pCurrAddresses->PhysicalAddressLength == 6) {
                macStr = QString("%1:%2:%3:%4:%5:%6")
                    .arg(pCurrAddresses->PhysicalAddress[0], 2, 16, QChar('0'))
                    .arg(pCurrAddresses->PhysicalAddress[1], 2, 16, QChar('0'))
                    .arg(pCurrAddresses->PhysicalAddress[2], 2, 16, QChar('0'))
                    .arg(pCurrAddresses->PhysicalAddress[3], 2, 16, QChar('0'))
                    .arg(pCurrAddresses->PhysicalAddress[4], 2, 16, QChar('0'))
                    .arg(pCurrAddresses->PhysicalAddress[5], 2, 16, QChar('0')).toUpper();
            }

            QString ipStr;
            PIP_ADAPTER_UNICAST_ADDRESS pUnicast = pCurrAddresses->FirstUnicastAddress;
            while (pUnicast) {
                if (pUnicast->Address.lpSockaddr->sa_family == AF_INET) {
                    sockaddr_in *sa_in = reinterpret_cast<sockaddr_in*>(pUnicast->Address.lpSockaddr);
                    ipStr = QHostAddress(ntohl(sa_in->sin_addr.s_addr)).toString();
                    break;
                }
                pUnicast = pUnicast->Next;
            }

            for (int i = 0; i < ifList.size(); ++i) {
                if (ifList[i].name.contains(adapterName, Qt::CaseInsensitive)) {
                    if (!friendlyName.isEmpty()) ifList[i].friendlyName = friendlyName;
                    if (!description.isEmpty() && ifList[i].description.isEmpty()) ifList[i].description = description;
                    if (!macStr.isEmpty()) ifList[i].macAddress = macStr;
                    if (!ipStr.isEmpty()) ifList[i].ipAddress = ipStr;
                    if (pCurrAddresses->Mtu > 0) ifList[i].mtu = pCurrAddresses->Mtu;
                }
            }

            pCurrAddresses = pCurrAddresses->Next;
        }
    }

    if (pAddresses) {
        free(pAddresses);
    }
#else
    Q_UNUSED(ifList);
#endif
}

QList<NetInterfaceInfo> PcapDriver::getInterfaces()
{
    QList<NetInterfaceInfo> result;
    if (!m_isLoaded || !fp_findalldevs || !fp_freealldevs) {
        return result;
    }

    pcap_if_t *alldevs = nullptr;
    char errbuf[256] = {0};

    if (fp_findalldevs(&alldevs, errbuf) == -1 || !alldevs) {
        m_loadError = QString("获取网卡设备失败: %1").arg(errbuf);
        return result;
    }

    for (pcap_if_t *d = alldevs; d != nullptr; d = d->next) {
        NetInterfaceInfo info;
        info.name = QString::fromLatin1(d->name);
        info.description = d->description ? QString::fromLocal8Bit(d->description) : "";
        info.friendlyName = info.description;
        info.isLoopback = (d->flags & 0x00000001) != 0;

        // Extract IP addresses from pcap_addr
        for (pcap_addr *a = d->addresses; a != nullptr; a = a->next) {
            if (a->addr && a->addr->sa_family == AF_INET) {
                sockaddr_in *sin = reinterpret_cast<sockaddr_in*>(a->addr);
                info.ipAddress = QHostAddress(ntohl(sin->sin_addr.s_addr)).toString();
                break;
            }
        }

        result.append(info);
    }

    fp_freealldevs(alldevs);

    // Complement friendly name and MAC via Windows IP Helper
    queryWin32AdapterInfo(result);

    return result;
}

bool PcapDriver::openDevice(const QString &deviceName, bool promiscuous, int snaplen, int timeoutMs)
{
    closeDevice();

    if (!m_isLoaded || !fp_open_live) {
        emit statusMessage("Npcap 驱动未正确加载！");
        return false;
    }

    char errbuf[256] = {0};
    int promisc = promiscuous ? 1 : 0;

    m_pcapHandle = fp_open_live(deviceName.toLatin1().constData(), snaplen, promisc, timeoutMs, errbuf);
    if (!m_pcapHandle) {
        emit statusMessage(QString("打开网卡失败: %1").arg(errbuf));
        return false;
    }

    if (fp_setmintocopy) {
        fp_setmintocopy(m_pcapHandle, 1);
    }

    m_currentDevName = deviceName;

    // Start background capture thread
    m_worker = new CaptureWorker(m_pcapHandle, this);
    connect(m_worker, &CaptureWorker::frameCaptured, this, &PcapDriver::onFrameCaptured);
    connect(m_worker, &CaptureWorker::captureError, this, &PcapDriver::onCaptureError);
    connect(m_worker, &QThread::finished, this, &PcapDriver::captureStopped);

    m_worker->start();
    emit statusMessage(QString("已启动监听网卡: %1 (混杂模式: %2)").arg(deviceName).arg(promiscuous ? "开启" : "关闭"));
    return true;
}

void PcapDriver::closeDevice()
{
    if (m_worker) {
        m_worker->stop();
        delete m_worker;
        m_worker = nullptr;
    }

    if (m_pcapHandle && fp_close) {
        fp_close(m_pcapHandle);
        m_pcapHandle = nullptr;
    }

    m_currentDevName.clear();
}

bool PcapDriver::isCapturing() const
{
    return (m_pcapHandle != nullptr && m_worker != nullptr && m_worker->isRunning());
}

bool PcapDriver::sendFrame(const QByteArray &frameData, QString *outError)
{
    QMutexLocker locker(&m_sendMutex);
    if (!m_pcapHandle || !fp_sendpacket) {
        if (outError) *outError = "网卡未打开或未初始化！";
        return false;
    }

    if (frameData.isEmpty()) {
        if (outError) *outError = "发送数据为空！";
        return false;
    }

    int ret = fp_sendpacket(m_pcapHandle,
                            reinterpret_cast<const uchar*>(frameData.constData()),
                            frameData.size());
    if (ret != 0) {
        QString err = fp_geterr ? QString::fromLatin1(fp_geterr(m_pcapHandle)) : "发送原始帧失败";
        if (outError) *outError = err;
        return false;
    }

    return true;
}

void PcapDriver::onFrameCaptured(const QByteArray &data, qint64 sec, qint64 usec)
{
    emit frameReceived(data, sec, usec);
}

void PcapDriver::onCaptureError(const QString &error)
{
    emit statusMessage(QString("抓包错误: %1").arg(error));
}
