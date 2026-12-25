// Copyright (C) 2026 mhlicq <mhlicq@163.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef ETHERNET_FRAME_H
#define ETHERNET_FRAME_H

#include <QString>
#include <QByteArray>
#include <QDateTime>
#include <QtGlobal>

struct EthernetFieldInfo {
    QString name;
    QString value;
    int byteOffset;
    int byteLength;
};

struct ProtocolLayerInfo {
    QString title;
    QString summary;
    int byteOffset;
    int byteLength;
    QList<EthernetFieldInfo> fields;
};

class EthernetFrame
{
public:
    EthernetFrame();

    // Parse raw Ethernet frame from network
    static EthernetFrame parse(const QByteArray &rawData, qint64 sec = 0, qint64 usec = 0, int frameIndex = 0);

    // Build raw Ethernet frame for transmission
    static QByteArray build(const QString &dstMac, const QString &srcMac,
                            quint16 etherType, const QByteArray &payload,
                            bool padTo60 = true);

    // Multi-protocol Tx builders (IPv4/UDP, Multicast UDP, IPv4/TCP, ARP)
    static QByteArray buildIpv4Udp(const QString &dstMac, const QString &srcMac,
                                   const QString &srcIp, const QString &dstIp,
                                   quint16 srcPort, quint16 dstPort,
                                   const QByteArray &appPayload,
                                   quint8 ttl = 64, bool padTo60 = true);

    static QByteArray buildIpv4Tcp(const QString &dstMac, const QString &srcMac,
                                   const QString &srcIp, const QString &dstIp,
                                   quint16 srcPort, quint16 dstPort,
                                   quint32 seqNum, quint32 ackNum,
                                   quint8 tcpFlags, quint16 windowSize,
                                   const QByteArray &appPayload,
                                   quint8 ttl = 64, bool padTo60 = true);

    static QByteArray buildArp(const QString &dstMac, const QString &srcMac,
                               quint16 opCode,
                               const QString &senderMac, const QString &senderIp,
                               const QString &targetMac, const QString &targetIp,
                               bool padTo60 = true);

    // MAC / IPv4 / Checksum Helpers
    static QString formatMac(const uchar *data);
    static bool parseMac(const QString &macStr, uchar *out);
    static bool parseIpv4(const QString &ipStr, uchar *out);
    static QString multicastIpToMac(const QString &ipStr);
    static quint16 internetChecksum(const uchar *data, int len);
    static QString getEtherTypeString(quint16 type);
    static quint32 calculateCrc32(const uchar *data, int len);

    // Get parsed field breakdown for UI tree and hex highlight
    QList<EthernetFieldInfo> getFieldBreakdown() const;
    QList<ProtocolLayerInfo> getLayeredBreakdown() const;

    // Attributes
    int index;
    qint64 timestampSec;
    qint64 timestampUsec;
    QString timeString;

    QString dstMac;
    QString srcMac;
    quint16 etherType;
    QString etherTypeDesc;

    bool hasVlan;
    quint16 vlanTci;
    quint16 vlanId;
    quint8 vlanPriority;

    int headerLength;
    QByteArray payload;
    QByteArray rawData;
    int frameLength;
    quint32 calculatedCrc32;

    // IP / Transport Layer Attributes (if IPv4 / ARP / IPv6)
    QString srcIp;
    QString dstIp;
    QString ipProtocol;
    quint16 srcPort;
    quint16 dstPort;
    QString displayProtocol;
    QString infoSummary;
    bool isRawMacOnly;

    bool isValid;
    QString errorString;
};

#endif // ETHERNET_FRAME_H
