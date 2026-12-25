// Copyright (C) 2026 mhlicq <mhlicq@163.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PCAP_DRIVER_H
#define PCAP_DRIVER_H

#include <QObject>
#include <QString>
#include <QList>
#include <QByteArray>
#include <QThread>
#include <QMutex>
#include <QLibrary>

#ifdef Q_OS_WIN
#include <winsock2.h>
#include <windows.h>
#endif

// Forward struct declarations for pcap
struct pcap_t;
struct pcap_pkthdr;
struct pcap_if;
struct pcap_addr;

struct NetInterfaceInfo {
    QString name;          // e.g. \Device\NPF_{GUID}
    QString description;   // e.g. Realtek PCIe GbE Family Controller
    QString friendlyName;   // e.g. Ethernet / 以太网
    QString macAddress;    // e.g. 00:E0:4C:68:01:23
    QString ipAddress;     // e.g. 192.168.1.100
    quint32 mtu = 1500;    // Maximum Transmission Unit in bytes (e.g. 1500 or 9000 for Jumbo Frame)
    bool isLoopback = false;
};

class CaptureWorker : public QThread
{
    Q_OBJECT
public:
    explicit CaptureWorker(pcap_t *handle, QObject *parent = nullptr);
    ~CaptureWorker() override;

    void stop();

signals:
    void frameCaptured(const QByteArray &data, qint64 sec, qint64 usec);
    void captureError(const QString &error);

protected:
    void run() override;

private:
    pcap_t *m_handle;
    bool m_running;
    QMutex m_mutex;
};

class PcapDriver : public QObject
{
    Q_OBJECT
public:
    explicit PcapDriver(QObject *parent = nullptr);
    ~PcapDriver() override;

    // Driver status
    bool isDriverLoaded() const;
    QString driverError() const;

    // Device management
    QList<NetInterfaceInfo> getInterfaces();

    // Capture control
    bool openDevice(const QString &deviceName, bool promiscuous = true, int snaplen = 65536, int timeoutMs = 10);
    void closeDevice();
    bool isCapturing() const;
    QString currentDeviceName() const { return m_currentDevName; }

    // Transmission
    bool sendFrame(const QByteArray &frameData, QString *outError = nullptr);

signals:
    void frameReceived(const QByteArray &data, qint64 sec, qint64 usec);
    void statusMessage(const QString &msg);
    void captureStopped();

private slots:
    void onFrameCaptured(const QByteArray &data, qint64 sec, qint64 usec);
    void onCaptureError(const QString &error);

private:
    bool loadPcapLibrary();
    void queryWin32AdapterInfo(QList<NetInterfaceInfo> &ifList);

    QLibrary m_pcapLib;
    bool m_isLoaded;
    QString m_loadError;

    pcap_t *m_pcapHandle;
    CaptureWorker *m_worker;
    QString m_currentDevName;
    QMutex m_sendMutex;
};

#endif // PCAP_DRIVER_H
