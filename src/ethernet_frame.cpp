// Copyright (C) 2026 mhlicq <mhlicq@163.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ethernet_frame.h"
#include <QRegularExpression>
#include <QDebug>

// Standard CRC32 table generator for Ethernet FCS (polynomial 0xEDB88320)
static quint32 crc32_table[256];
static bool crc32_table_initialized = false;

static void init_crc32_table()
{
    if (crc32_table_initialized) return;
    for (quint32 i = 0; i < 256; ++i) {
        quint32 c = i;
        for (int j = 0; j < 8; ++j) {
            if (c & 1) {
                c = 0xEDB88320L ^ (c >> 1);
            } else {
                c = c >> 1;
            }
        }
        crc32_table[i] = c;
    }
    crc32_table_initialized = true;
}

quint32 EthernetFrame::calculateCrc32(const uchar *data, int len)
{
    init_crc32_table();
    quint32 crc = 0xFFFFFFFF;
    for (int i = 0; i < len; ++i) {
        crc = crc32_table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
    }
    return ~crc;
}


EthernetFrame::EthernetFrame()
    : index(0)
    , timestampSec(0)
    , timestampUsec(0)
    , etherType(0)
    , hasVlan(false)
    , vlanTci(0)
    , vlanId(0)
    , vlanPriority(0)
    , headerLength(14)
    , frameLength(0)
    , calculatedCrc32(0)
    , srcPort(0)
    , dstPort(0)
    , isRawMacOnly(true)
    , isValid(false)
{
}


QString EthernetFrame::formatMac(const uchar *data)
{
    return QString("%1:%2:%3:%4:%5:%6")
        .arg(data[0], 2, 16, QLatin1Char('0'))
        .arg(data[1], 2, 16, QLatin1Char('0'))
        .arg(data[2], 2, 16, QLatin1Char('0'))
        .arg(data[3], 2, 16, QLatin1Char('0'))
        .arg(data[4], 2, 16, QLatin1Char('0'))
        .arg(data[5], 2, 16, QLatin1Char('0')).toUpper();
}

bool EthernetFrame::parseMac(const QString &macStr, uchar *out)
{
    QString cleaned = macStr.trimmed();
    cleaned.replace("-", ":");
    QStringList parts = cleaned.split(":");
    if (parts.size() != 6) {
        return false;
    }

    for (int i = 0; i < 6; ++i) {
        bool ok = false;
        uint val = parts[i].toUInt(&ok, 16);
        if (!ok || val > 255) {
            return false;
        }
        out[i] = static_cast<uchar>(val);
    }
    return true;
}

QString EthernetFrame::getEtherTypeString(quint16 type)
{
    switch (type) {
    case 0x0800: return "0x0800 (IPv4)";
    case 0x0806: return "0x0806 (ARP)";
    case 0x86DD: return "0x86DD (IPv6)";
    case 0x8100: return "0x8100 (VLAN)";
    case 0x88A8: return "0x88A8 (QinQ)";
    case 0x88F7: return "0x88F7 (PTP/1588)";
    case 0x88B5: return "0x88B5 (FPGA实验1)";
    case 0x88B6: return "0x88B6 (FPGA实验2)";
    case 0x88E5: return "0x88E5 (MACsec)";
    case 0x88CC: return "0x88CC (LLDP)";
    case 0x8808: return "0x8808 (FlowCtrl)";
    case 0x8847: return "0x8847 (MPLS)";
    case 0x88E3: return "0x88E3 (MRP)";
    case 0x8892: return "0x8892 (PROFINET)";
    case 0x88A4: return "0x88A4 (EtherCAT)";
    case 0x8906: return "0x8906 (FCoE)";
    default:
        if (type <= 1500) {
            return QString("0x%1 (Len %2)").arg(type, 4, 16, QLatin1Char('0')).arg(type);
        }
        return QString("0x%1 (Custom)").arg(type, 4, 16, QLatin1Char('0')).toUpper();
    }
}

EthernetFrame EthernetFrame::parse(const QByteArray &rawData, qint64 sec, qint64 usec, int frameIndex)
{
    EthernetFrame frame;
    frame.rawData = rawData;
    frame.frameLength = rawData.size();
    frame.index = frameIndex;
    frame.timestampSec = sec;
    frame.timestampUsec = usec;

    if (sec > 0) {
        QDateTime dt = QDateTime::fromMSecsSinceEpoch(sec * 1000 + usec / 1000);
        frame.timeString = dt.toString("hh:mm:ss.zzz") + QString(".%1").arg(usec % 1000, 3, 10, QChar('0'));
    } else {
        frame.timeString = QDateTime::currentDateTime().toString("hh:mm:ss.zzz");
    }

    if (rawData.size() < 14) {
        frame.isValid = false;
        frame.errorString = QString("Frame too short (%1 bytes, minimum is 14)").arg(rawData.size());
        return frame;
    }

    const uchar *data = reinterpret_cast<const uchar*>(rawData.constData());

    // 1. Destination MAC (6 bytes)
    frame.dstMac = formatMac(data);

    // 2. Source MAC (6 bytes)
    frame.srcMac = formatMac(data + 6);

    // 3. EtherType / 802.1Q VLAN
    quint16 type = (static_cast<quint16>(data[12]) << 8) | data[13];
    int offset = 14;

    if (type == 0x8100 || type == 0x88A8) {
        if (rawData.size() >= 18) {
            frame.hasVlan = true;
            frame.vlanTci = (static_cast<quint16>(data[14]) << 8) | data[15];
            frame.vlanPriority = (frame.vlanTci >> 13) & 0x07;
            frame.vlanId = frame.vlanTci & 0x0FFF;
            frame.etherType = (static_cast<quint16>(data[16]) << 8) | data[17];
            offset = 18;
        } else {
            frame.etherType = type;
        }
    } else {
        frame.hasVlan = false;
        frame.etherType = type;
    }

    frame.headerLength = offset;
    frame.etherTypeDesc = getEtherTypeString(frame.etherType);

    // 4. Payload & Multi-Layer Protocol Dissection (L2 / L3 / L4)
    frame.isRawMacOnly = true;
    frame.displayProtocol = QString("MAC (0x%1)").arg(frame.etherType, 4, 16, QLatin1Char('0')).toUpper();
    if (frame.etherType == 0x88B5) frame.displayProtocol = "MAC (FPGA1)";
    else if (frame.etherType == 0x88B6) frame.displayProtocol = "MAC (FPGA2)";
    else if (frame.etherType == 0x88F7) frame.displayProtocol = "PTP (1588)";
    else if (frame.etherType == 0x88CC) frame.displayProtocol = "LLDP";

    if (rawData.size() > offset) {
        frame.payload = rawData.mid(offset);
        const uchar *pData = reinterpret_cast<const uchar*>(frame.payload.constData());
        int pLen = frame.payload.size();

        // IPv4 (0x0800) with valid Version == 4 and IHL >= 5
        if (frame.etherType == 0x0800 && pLen >= 20 && ((pData[0] >> 4) == 4) && ((pData[0] & 0x0F) >= 5)) {
            int ihl = (pData[0] & 0x0F) * 4;
            if (pLen >= ihl) {
                frame.isRawMacOnly = false;
                frame.srcIp = QString("%1.%2.%3.%4").arg(pData[12]).arg(pData[13]).arg(pData[14]).arg(pData[15]);
                frame.dstIp = QString("%1.%2.%3.%4").arg(pData[16]).arg(pData[17]).arg(pData[18]).arg(pData[19]);
                quint16 ipTotalLen = (static_cast<quint16>(pData[2]) << 8) | pData[3];
                uchar ttl = pData[8];
                uchar proto = pData[9];
                int l4Avail = pLen - ihl;
                const uchar *l4 = pData + ihl;

                if (proto == 1) {
                    // ICMP
                    frame.ipProtocol = "ICMP (1)";
                    frame.displayProtocol = "ICMP";
                    if (l4Avail >= 8) {
                        uchar icmpType = l4[0];
                        uchar icmpCode = l4[1];
                        quint16 icmpId = (static_cast<quint16>(l4[4]) << 8) | l4[5];
                        quint16 icmpSeq = (static_cast<quint16>(l4[6]) << 8) | l4[7];
                        if (icmpType == 8 && icmpCode == 0) {
                            frame.infoSummary = QString("%1 → %2 | Echo (ping) request  id=0x%3, seq=%4, ttl=%5")
                                .arg(frame.srcIp, frame.dstIp)
                                .arg(icmpId, 4, 16, QLatin1Char('0'))
                                .arg(icmpSeq).arg(ttl);
                        } else if (icmpType == 0 && icmpCode == 0) {
                            frame.infoSummary = QString("%1 → %2 | Echo (ping) reply    id=0x%3, seq=%4, ttl=%5")
                                .arg(frame.srcIp, frame.dstIp)
                                .arg(icmpId, 4, 16, QLatin1Char('0'))
                                .arg(icmpSeq).arg(ttl);
                        } else if (icmpType == 3) {
                            frame.infoSummary = QString("%1 → %2 | Destination unreachable (code=%3)")
                                .arg(frame.srcIp, frame.dstIp).arg(icmpCode);
                        } else if (icmpType == 11) {
                            frame.infoSummary = QString("%1 → %2 | Time-to-live exceeded (code=%3)")
                                .arg(frame.srcIp, frame.dstIp).arg(icmpCode);
                        } else {
                            frame.infoSummary = QString("%1 → %2 | ICMP Type=%3 Code=%4 ttl=%5")
                                .arg(frame.srcIp, frame.dstIp).arg(icmpType).arg(icmpCode).arg(ttl);
                        }
                    } else {
                        frame.infoSummary = QString("%1 → %2 | ICMP (%3B)").arg(frame.srcIp, frame.dstIp).arg(l4Avail);
                    }
                } else if (proto == 17) {
                    // UDP (check Multicast)
                    frame.ipProtocol = "UDP (17)";
                    bool isMcast = (pData[16] >= 224 && pData[16] <= 239);
                    frame.displayProtocol = isMcast ? "UDP 组播" : "UDP";
                    if (l4Avail >= 8) {
                        frame.srcPort = (static_cast<quint16>(l4[0]) << 8) | l4[1];
                        frame.dstPort = (static_cast<quint16>(l4[2]) << 8) | l4[3];
                        quint16 udpLen = (static_cast<quint16>(l4[4]) << 8) | l4[5];
                        int appLen = qMax(0, static_cast<int>(udpLen) - 8);
                        frame.infoSummary = QString("%1:%2 → %3:%4 | Len=%5")
                            .arg(frame.srcIp).arg(frame.srcPort)
                            .arg(frame.dstIp).arg(frame.dstPort)
                            .arg(appLen);
                    } else {
                        frame.infoSummary = QString("%1 → %2 | UDP (truncated)").arg(frame.srcIp, frame.dstIp);
                    }
                } else if (proto == 6) {
                    // TCP
                    frame.ipProtocol = "TCP (6)";
                    frame.displayProtocol = "TCP";
                    if (l4Avail >= 20) {
                        frame.srcPort = (static_cast<quint16>(l4[0]) << 8) | l4[1];
                        frame.dstPort = (static_cast<quint16>(l4[2]) << 8) | l4[3];
                        quint32 seq = (static_cast<quint32>(l4[4]) << 24) | (static_cast<quint32>(l4[5]) << 16) |
                                      (static_cast<quint32>(l4[6]) << 8) | l4[7];
                        quint32 ack = (static_cast<quint32>(l4[8]) << 24) | (static_cast<quint32>(l4[9]) << 16) |
                                      (static_cast<quint32>(l4[10]) << 8) | l4[11];
                        int tcpHdrLen = ((l4[12] >> 4) & 0x0F) * 4;
                        uchar flags = l4[13];
                        quint16 win = (static_cast<quint16>(l4[14]) << 8) | l4[15];
                        QStringList fl;
                        if (flags & 0x02) fl << "SYN";
                        if (flags & 0x10) fl << "ACK";
                        if (flags & 0x08) fl << "PSH";
                        if (flags & 0x01) fl << "FIN";
                        if (flags & 0x04) fl << "RST";
                        if (flags & 0x20) fl << "URG";
                        int tcpPayloadLen = qMax(0, static_cast<int>(ipTotalLen) - ihl - tcpHdrLen);
                        frame.infoSummary = QString("%1:%2 → %3:%4 | [%5] Seq=%6 Ack=%7 Win=%8 Len=%9")
                            .arg(frame.srcIp).arg(frame.srcPort)
                            .arg(frame.dstIp).arg(frame.dstPort)
                            .arg(fl.isEmpty() ? "NONE" : fl.join(", "))
                            .arg(seq).arg(ack).arg(win).arg(tcpPayloadLen);
                    } else {
                        frame.infoSummary = QString("%1 → %2 | TCP (truncated)").arg(frame.srcIp, frame.dstIp);
                    }
                } else {
                    frame.ipProtocol = QString("Proto-%1").arg(proto);
                    frame.displayProtocol = QString("IPv4 (%1)").arg(proto);
                    frame.infoSummary = QString("%1 → %2 | IPv4 Proto=%3 TotalLen=%4")
                        .arg(frame.srcIp, frame.dstIp).arg(proto).arg(ipTotalLen);
                }
            }
        }
        // ARP (0x0806)
        else if (frame.etherType == 0x0806 && pLen >= 28) {
            frame.isRawMacOnly = false;
            frame.displayProtocol = "ARP";
            frame.srcIp = QString("%1.%2.%3.%4").arg(pData[14]).arg(pData[15]).arg(pData[16]).arg(pData[17]);
            frame.dstIp = QString("%1.%2.%3.%4").arg(pData[24]).arg(pData[25]).arg(pData[26]).arg(pData[27]);
            QString senderMac = formatMac(pData + 8);
            quint16 op = (static_cast<quint16>(pData[6]) << 8) | pData[7];
            frame.ipProtocol = (op == 1) ? "ARP Request" : (op == 2 ? "ARP Reply" : "ARP");
            if (op == 1) {
                frame.infoSummary = QString("Who has %1? Tell %2").arg(frame.dstIp, frame.srcIp);
            } else if (op == 2) {
                frame.infoSummary = QString("%1 is at %2").arg(frame.srcIp, senderMac);
            } else {
                frame.infoSummary = QString("ARP Opcode=%1 (%2 → %3)").arg(op).arg(frame.srcIp, frame.dstIp);
            }
        }
        // IPv6 (0x86DD)
        else if (frame.etherType == 0x86DD && pLen >= 40) {
            frame.isRawMacOnly = false;
            frame.displayProtocol = "IPv6";
            frame.srcIp = QString("%1:%2:%3:%4").arg((pData[8]<<8)|pData[9], 0, 16).arg((pData[10]<<8)|pData[11], 0, 16).arg((pData[20]<<8)|pData[21], 0, 16).arg((pData[22]<<8)|pData[23], 0, 16);
            frame.dstIp = QString("%1:%2:%3:%4").arg((pData[24]<<8)|pData[25], 0, 16).arg((pData[26]<<8)|pData[27], 0, 16).arg((pData[36]<<8)|pData[37], 0, 16).arg((pData[38]<<8)|pData[39], 0, 16);
            frame.ipProtocol = "IPv6";
            uchar nextHdr = pData[6];
            QString nhStr = (nextHdr == 58) ? "ICMPv6" : (nextHdr == 17 ? "UDP" : (nextHdr == 6 ? "TCP" : QString("NextHdr=%1").arg(nextHdr)));
            frame.infoSummary = QString("%1 → %2 | %3 (%4B)").arg(frame.srcIp, frame.dstIp, nhStr).arg(pLen - 40);
        }

        // Pure MAC / L2 Raw Frame fallback info
        if (frame.infoSummary.isEmpty()) {
            QString hexPreview = frame.payload.left(24).toHex(' ').toUpper();
            if (frame.payload.size() > 24) hexPreview += " ...";
            frame.infoSummary = QString("[纯MAC] 载荷 %1B: %2").arg(frame.payload.size()).arg(hexPreview);
        }
    } else {
        frame.payload.clear();
        frame.infoSummary = "[纯MAC] 无载荷 (0B)";
    }

    // 5. CRC calculation
    frame.calculatedCrc32 = calculateCrc32(data, rawData.size());
    frame.isValid = true;

    return frame;
}

QByteArray EthernetFrame::build(const QString &dstMac, const QString &srcMac,
                               quint16 etherType, const QByteArray &payload,
                               bool padTo60)
{
    QByteArray frame;
    frame.resize(14);
    uchar *data = reinterpret_cast<uchar*>(frame.data());

    uchar dst[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    uchar src[6] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

    parseMac(dstMac, dst);
    parseMac(srcMac, src);

    memcpy(data, dst, 6);
    memcpy(data + 6, src, 6);

    data[12] = static_cast<uchar>((etherType >> 8) & 0xFF);
    data[13] = static_cast<uchar>(etherType & 0xFF);

    frame.append(payload);

    if (padTo60 && frame.size() < 60) {
        int padBytes = 60 - frame.size();
        frame.append(QByteArray(padBytes, 0x00));
    }

    return frame;
}

bool EthernetFrame::parseIpv4(const QString &ipStr, uchar *out)
{
    QStringList parts = ipStr.trimmed().split('.');
    if (parts.size() != 4) return false;
    for (int i = 0; i < 4; ++i) {
        bool ok = false;
        uint val = parts[i].toUInt(&ok, 10);
        if (!ok || val > 255) return false;
        out[i] = static_cast<uchar>(val);
    }
    return true;
}

QString EthernetFrame::multicastIpToMac(const QString &ipStr)
{
    uchar ip[4] = {224, 0, 0, 1};
    if (!parseIpv4(ipStr, ip)) {
        return "01:00:5E:00:00:01";
    }
    uchar mac[6] = {
        0x01, 0x00, 0x5E,
        static_cast<uchar>(ip[1] & 0x7F),
        ip[2],
        ip[3]
    };
    return formatMac(mac);
}

quint16 EthernetFrame::internetChecksum(const uchar *data, int len)
{
    quint32 sum = 0;
    int i = 0;
    while (i + 1 < len) {
        quint16 word = (static_cast<quint16>(data[i]) << 8) | data[i + 1];
        sum += word;
        i += 2;
    }
    if (i < len) {
        sum += static_cast<quint16>(data[i]) << 8;
    }
    while (sum >> 16) {
        sum = (sum & 0xFFFF) + (sum >> 16);
    }
    return static_cast<quint16>(~sum & 0xFFFF);
}

static quint16 transportChecksum(const uchar *srcIp, const uchar *dstIp, uchar proto,
                                 const uchar *segment, int segLen)
{
    QByteArray pseudo;
    pseudo.reserve(12 + segLen + (segLen & 1));
    pseudo.append(reinterpret_cast<const char*>(srcIp), 4);
    pseudo.append(reinterpret_cast<const char*>(dstIp), 4);
    pseudo.append(static_cast<char>(0));
    pseudo.append(static_cast<char>(proto));
    pseudo.append(static_cast<char>((segLen >> 8) & 0xFF));
    pseudo.append(static_cast<char>(segLen & 0xFF));
    pseudo.append(reinterpret_cast<const char*>(segment), segLen);
    return EthernetFrame::internetChecksum(reinterpret_cast<const uchar*>(pseudo.constData()), pseudo.size());
}

QByteArray EthernetFrame::buildIpv4Udp(const QString &dstMac, const QString &srcMac,
                                       const QString &srcIp, const QString &dstIp,
                                       quint16 srcPort, quint16 dstPort,
                                       const QByteArray &appPayload,
                                       quint8 ttl, bool padTo60)
{
    static quint16 s_ipId = 0x1000;
    uchar sIp[4] = {192, 168, 1, 100};
    uchar dIp[4] = {192, 168, 1, 255};
    parseIpv4(srcIp, sIp);
    parseIpv4(dstIp, dIp);

    int udpLen = 8 + appPayload.size();
    int ipTotalLen = 20 + udpLen;

    QByteArray ipPacket;
    ipPacket.resize(20 + 8);
    uchar *p = reinterpret_cast<uchar*>(ipPacket.data());
    memset(p, 0, 28);

    // IPv4 Header (20 bytes)
    p[0] = 0x45; // IPv4, IHL=5
    p[1] = 0x00; // DSCP/ECN
    p[2] = static_cast<uchar>((ipTotalLen >> 8) & 0xFF);
    p[3] = static_cast<uchar>(ipTotalLen & 0xFF);
    quint16 id = s_ipId++;
    p[4] = static_cast<uchar>((id >> 8) & 0xFF);
    p[5] = static_cast<uchar>(id & 0xFF);
    p[6] = 0x40; // Don't Fragment
    p[7] = 0x00;
    p[8] = ttl;
    p[9] = 17;   // UDP
    memcpy(p + 12, sIp, 4);
    memcpy(p + 16, dIp, 4);
    quint16 ipCsum = internetChecksum(p, 20);
    p[10] = static_cast<uchar>((ipCsum >> 8) & 0xFF);
    p[11] = static_cast<uchar>(ipCsum & 0xFF);

    // UDP Header (8 bytes)
    uchar *u = p + 20;
    u[0] = static_cast<uchar>((srcPort >> 8) & 0xFF);
    u[1] = static_cast<uchar>(srcPort & 0xFF);
    u[2] = static_cast<uchar>((dstPort >> 8) & 0xFF);
    u[3] = static_cast<uchar>(dstPort & 0xFF);
    u[4] = static_cast<uchar>((udpLen >> 8) & 0xFF);
    u[5] = static_cast<uchar>(udpLen & 0xFF);
    u[6] = 0;
    u[7] = 0;

    ipPacket.append(appPayload);

    // Compute UDP checksum over pseudo-header + UDP segment
    quint16 udpCsum = transportChecksum(sIp, dIp, 17,
                                        reinterpret_cast<const uchar*>(ipPacket.constData()) + 20,
                                        udpLen);
    if (udpCsum == 0) udpCsum = 0xFFFF;
    uchar *uFinal = reinterpret_cast<uchar*>(ipPacket.data()) + 20;
    uFinal[6] = static_cast<uchar>((udpCsum >> 8) & 0xFF);
    uFinal[7] = static_cast<uchar>(udpCsum & 0xFF);

    return build(dstMac, srcMac, 0x0800, ipPacket, padTo60);
}

QByteArray EthernetFrame::buildIpv4Tcp(const QString &dstMac, const QString &srcMac,
                                       const QString &srcIp, const QString &dstIp,
                                       quint16 srcPort, quint16 dstPort,
                                       quint32 seqNum, quint32 ackNum,
                                       quint8 tcpFlags, quint16 windowSize,
                                       const QByteArray &appPayload,
                                       quint8 ttl, bool padTo60)
{
    static quint16 s_tcpIpId = 0x4000;
    uchar sIp[4] = {192, 168, 1, 100};
    uchar dIp[4] = {192, 168, 1, 1};
    parseIpv4(srcIp, sIp);
    parseIpv4(dstIp, dIp);

    int tcpLen = 20 + appPayload.size();
    int ipTotalLen = 20 + tcpLen;

    QByteArray ipPacket;
    ipPacket.resize(20 + 20);
    uchar *p = reinterpret_cast<uchar*>(ipPacket.data());
    memset(p, 0, 40);

    // IPv4 Header (20 bytes)
    p[0] = 0x45;
    p[2] = static_cast<uchar>((ipTotalLen >> 8) & 0xFF);
    p[3] = static_cast<uchar>(ipTotalLen & 0xFF);
    quint16 id = s_tcpIpId++;
    p[4] = static_cast<uchar>((id >> 8) & 0xFF);
    p[5] = static_cast<uchar>(id & 0xFF);
    p[6] = 0x40;
    p[8] = ttl;
    p[9] = 6; // TCP
    memcpy(p + 12, sIp, 4);
    memcpy(p + 16, dIp, 4);
    quint16 ipCsum = internetChecksum(p, 20);
    p[10] = static_cast<uchar>((ipCsum >> 8) & 0xFF);
    p[11] = static_cast<uchar>(ipCsum & 0xFF);

    // TCP Header (20 bytes)
    uchar *t = p + 20;
    t[0] = static_cast<uchar>((srcPort >> 8) & 0xFF);
    t[1] = static_cast<uchar>(srcPort & 0xFF);
    t[2] = static_cast<uchar>((dstPort >> 8) & 0xFF);
    t[3] = static_cast<uchar>(dstPort & 0xFF);
    t[4] = static_cast<uchar>((seqNum >> 24) & 0xFF);
    t[5] = static_cast<uchar>((seqNum >> 16) & 0xFF);
    t[6] = static_cast<uchar>((seqNum >> 8) & 0xFF);
    t[7] = static_cast<uchar>(seqNum & 0xFF);
    t[8] = static_cast<uchar>((ackNum >> 24) & 0xFF);
    t[9] = static_cast<uchar>((ackNum >> 16) & 0xFF);
    t[10] = static_cast<uchar>((ackNum >> 8) & 0xFF);
    t[11] = static_cast<uchar>(ackNum & 0xFF);
    t[12] = 0x50; // Data offset = 5 (20 bytes)
    t[13] = tcpFlags;
    t[14] = static_cast<uchar>((windowSize >> 8) & 0xFF);
    t[15] = static_cast<uchar>(windowSize & 0xFF);

    ipPacket.append(appPayload);

    quint16 tcpCsum = transportChecksum(sIp, dIp, 6,
                                        reinterpret_cast<const uchar*>(ipPacket.constData()) + 20,
                                        tcpLen);
    uchar *tFinal = reinterpret_cast<uchar*>(ipPacket.data()) + 20;
    tFinal[16] = static_cast<uchar>((tcpCsum >> 8) & 0xFF);
    tFinal[17] = static_cast<uchar>(tcpCsum & 0xFF);

    return build(dstMac, srcMac, 0x0800, ipPacket, padTo60);
}

QByteArray EthernetFrame::buildArp(const QString &dstMac, const QString &srcMac,
                                   quint16 opCode,
                                   const QString &senderMac, const QString &senderIp,
                                   const QString &targetMac, const QString &targetIp,
                                   bool padTo60)
{
    QByteArray arp;
    arp.resize(28);
    uchar *a = reinterpret_cast<uchar*>(arp.data());
    memset(a, 0, 28);

    a[0] = 0x00; a[1] = 0x01; // HTYPE: Ethernet (1)
    a[2] = 0x08; a[3] = 0x00; // PTYPE: IPv4 (0x0800)
    a[4] = 6;                 // HLEN
    a[5] = 4;                 // PLEN
    a[6] = static_cast<uchar>((opCode >> 8) & 0xFF);
    a[7] = static_cast<uchar>(opCode & 0xFF);

    uchar sMac[6] = {0}, tMac[6] = {0};
    uchar sIp[4] = {192, 168, 1, 100}, tIp[4] = {192, 168, 1, 1};
    parseMac(senderMac, sMac);
    parseMac(targetMac, tMac);
    parseIpv4(senderIp, sIp);
    parseIpv4(targetIp, tIp);

    memcpy(a + 8,  sMac, 6);
    memcpy(a + 14, sIp,  4);
    memcpy(a + 18, tMac, 6);
    memcpy(a + 24, tIp,  4);

    return build(dstMac, srcMac, 0x0806, arp, padTo60);
}

QList<EthernetFieldInfo> EthernetFrame::getFieldBreakdown() const
{
    QList<EthernetFieldInfo> list;
    if (!isValid) {
        list.append({"Error", errorString, 0, frameLength});
        return list;
    }

    // 1. Destination MAC
    list.append({
        "Destination MAC",
        dstMac + (dstMac == "FF:FF:FF:FF:FF:FF" ? " (Broadcast)" : ""),
        0, 6
    });

    // 2. Source MAC
    list.append({
        "Source MAC",
        srcMac,
        6, 6
    });

    // 3. VLAN (if present)
    if (hasVlan) {
        list.append({
            "802.1Q VLAN Tag",
            QString("VID: %1, Priority: %2").arg(vlanId).arg(vlanPriority),
            12, 4
        });
        list.append({
            "EtherType",
            etherTypeDesc,
            16, 2
        });
    } else {
        list.append({
            "EtherType",
            etherTypeDesc,
            12, 2
        });
    }

    // IP Layer Details (if parsed)
    if (!srcIp.isEmpty()) {
        list.append({
            "IP Source",
            srcIp,
            headerLength + (etherType == 0x0806 ? 14 : 12), 4
        });
        list.append({
            "IP Destination",
            dstIp,
            headerLength + (etherType == 0x0806 ? 24 : 16), 4
        });
        if (!ipProtocol.isEmpty()) {
            list.append({
                "Protocol",
                ipProtocol,
                headerLength + (etherType == 0x0806 ? 6 : 9), 1
            });
        }
    }

    // 4. Payload
    if (!payload.isEmpty()) {
        list.append({
            QString("Payload (%1 bytes)").arg(payload.size()),
            QString("Data Length: %1 bytes").arg(payload.size()),
            headerLength, payload.size()
        });
    }

    // 5. Calculated FCS
    list.append({
        "Frame CRC32 (Calculated)",
        QString("0x%1").arg(calculatedCrc32, 8, 16, QLatin1Char('0')).toUpper(),
        0, frameLength
    });

    return list;
}

QList<ProtocolLayerInfo> EthernetFrame::getLayeredBreakdown() const
{
    QList<ProtocolLayerInfo> layers;
    if (!isValid) {
        ProtocolLayerInfo errLayer;
        errLayer.title = "Invalid Frame";
        errLayer.summary = errorString;
        errLayer.byteOffset = 0;
        errLayer.byteLength = frameLength;
        layers.append(errLayer);
        return layers;
    }

    // Layer 2: Ethernet II
    ProtocolLayerInfo eth;
    eth.title = "Ethernet II (以太网二层首部)";
    eth.summary = QString("Src: %1, Dst: %2, Type: %3").arg(srcMac, dstMac, etherTypeDesc);
    eth.byteOffset = 0;
    eth.byteLength = headerLength;
    eth.fields.append({"Destination MAC", dstMac + (dstMac == "FF:FF:FF:FF:FF:FF" ? " (Broadcast)" : ""), 0, 6});
    eth.fields.append({"Source MAC", srcMac, 6, 6});
    if (hasVlan) {
        eth.fields.append({"802.1Q VLAN Tag", QString("VID: %1, Priority: %2").arg(vlanId).arg(vlanPriority), 12, 4});
        eth.fields.append({"EtherType", etherTypeDesc, 16, 2});
    } else {
        eth.fields.append({"EtherType", etherTypeDesc, 12, 2});
    }
    eth.fields.append({"Frame CRC32 (Calculated)", QString("0x%1").arg(calculatedCrc32, 8, 16, QLatin1Char('0')).toUpper(), 0, frameLength});
    layers.append(eth);

    const uchar *pData = reinterpret_cast<const uchar*>(payload.constData());
    int pLen = payload.size();

    // Layer 3 & 4: IPv4
    if (etherType == 0x0800 && pLen >= 20 && ((pData[0] >> 4) == 4) && ((pData[0] & 0x0F) >= 5)) {
        int ihl = (pData[0] & 0x0F) * 4;
        if (pLen >= ihl) {
            quint16 ipTotalLen = (static_cast<quint16>(pData[2]) << 8) | pData[3];
            quint16 ipId = (static_cast<quint16>(pData[4]) << 8) | pData[5];
            uchar ttl = pData[8];
            uchar proto = pData[9];
            quint16 ipCsum = (static_cast<quint16>(pData[10]) << 8) | pData[11];

            ProtocolLayerInfo ipLayer;
            ipLayer.title = "Internet Protocol Version 4 (IPv4)";
            ipLayer.summary = QString("Src: %1, Dst: %2, TTL: %3, Proto: %4").arg(srcIp, dstIp).arg(ttl).arg(ipProtocol);
            ipLayer.byteOffset = headerLength;
            ipLayer.byteLength = ihl;
            ipLayer.fields.append({"Version / Header Length", QString("IPv4, %1 bytes").arg(ihl), headerLength, 1});
            ipLayer.fields.append({"Total Length", QString("%1 bytes").arg(ipTotalLen), headerLength + 2, 2});
            ipLayer.fields.append({"Identification", QString("0x%1 (%2)").arg(ipId, 4, 16, QLatin1Char('0')).toUpper().arg(ipId), headerLength + 4, 2});
            ipLayer.fields.append({"Time to Live (TTL)", QString::number(ttl), headerLength + 8, 1});
            ipLayer.fields.append({"Protocol", ipProtocol, headerLength + 9, 1});
            ipLayer.fields.append({"Header Checksum", QString("0x%1").arg(ipCsum, 4, 16, QLatin1Char('0')).toUpper(), headerLength + 10, 2});
            ipLayer.fields.append({"Source IP Address", srcIp, headerLength + 12, 4});
            ipLayer.fields.append({"Destination IP Address", dstIp, headerLength + 16, 4});
            layers.append(ipLayer);

            int l4Off = headerLength + ihl;
            int l4Len = pLen - ihl;
            const uchar *l4 = pData + ihl;

            if (proto == 1 && l4Len >= 8) {
                // ICMP Layer
                uchar icmpType = l4[0];
                uchar icmpCode = l4[1];
                quint16 icmpCsum = (static_cast<quint16>(l4[2]) << 8) | l4[3];
                quint16 icmpId = (static_cast<quint16>(l4[4]) << 8) | l4[5];
                quint16 icmpSeq = (static_cast<quint16>(l4[6]) << 8) | l4[7];
                QString typeDesc = (icmpType == 8) ? "8 (Echo / Ping Request)"
                                 : (icmpType == 0) ? "0 (Echo / Ping Reply)"
                                 : (icmpType == 3) ? "3 (Destination Unreachable)"
                                 : (icmpType == 11) ? "11 (Time Exceeded)"
                                 : QString::number(icmpType);

                ProtocolLayerInfo icmpLayer;
                icmpLayer.title = "Internet Control Message Protocol (ICMP)";
                icmpLayer.summary = QString("Type: %1, ID: 0x%2, Seq: %3")
                    .arg(typeDesc).arg(icmpId, 4, 16, QLatin1Char('0')).arg(icmpSeq);
                icmpLayer.byteOffset = l4Off;
                icmpLayer.byteLength = l4Len;
                icmpLayer.fields.append({"Type", typeDesc, l4Off, 1});
                icmpLayer.fields.append({"Code", QString::number(icmpCode), l4Off + 1, 1});
                icmpLayer.fields.append({"Checksum", QString("0x%1").arg(icmpCsum, 4, 16, QLatin1Char('0')).toUpper(), l4Off + 2, 2});
                icmpLayer.fields.append({"Identifier (BE)", QString("0x%1 (%2)").arg(icmpId, 4, 16, QLatin1Char('0')).arg(icmpId), l4Off + 4, 2});
                icmpLayer.fields.append({"Sequence Number (BE)", QString("%1 (0x%2)").arg(icmpSeq).arg(icmpSeq, 4, 16, QLatin1Char('0')), l4Off + 6, 2});
                if (l4Len > 8) {
                    icmpLayer.fields.append({"ICMP Data", QString("%1 bytes").arg(l4Len - 8), l4Off + 8, l4Len - 8});
                }
                layers.append(icmpLayer);
                return layers;
            } else if (proto == 17 && l4Len >= 8) {
                // UDP Layer
                quint16 sPort = (static_cast<quint16>(l4[0]) << 8) | l4[1];
                quint16 dPort = (static_cast<quint16>(l4[2]) << 8) | l4[3];
                quint16 udpLen = (static_cast<quint16>(l4[4]) << 8) | l4[5];
                quint16 udpCsum = (static_cast<quint16>(l4[6]) << 8) | l4[7];

                ProtocolLayerInfo udpLayer;
                udpLayer.title = "User Datagram Protocol (UDP)";
                udpLayer.summary = QString("Src Port: %1, Dst Port: %2, Len: %3").arg(sPort).arg(dPort).arg(qMax(0, static_cast<int>(udpLen) - 8));
                udpLayer.byteOffset = l4Off;
                udpLayer.byteLength = 8;
                udpLayer.fields.append({"Source Port", QString::number(sPort), l4Off, 2});
                udpLayer.fields.append({"Destination Port", QString::number(dPort), l4Off + 2, 2});
                udpLayer.fields.append({"Length", QString("%1 bytes (Payload %2 bytes)").arg(udpLen).arg(qMax(0, static_cast<int>(udpLen) - 8)), l4Off + 4, 2});
                udpLayer.fields.append({"Checksum", QString("0x%1").arg(udpCsum, 4, 16, QLatin1Char('0')).toUpper(), l4Off + 6, 2});
                layers.append(udpLayer);

                int appLen = l4Len - 8;
                if (appLen > 0) {
                    ProtocolLayerInfo dataLayer;
                    dataLayer.title = QString("Data (UDP 应用层净载荷 · %1 bytes)").arg(appLen);
                    dataLayer.summary = rawData.mid(l4Off + 8, qMin(24, appLen)).toHex(' ').toUpper();
                    dataLayer.byteOffset = l4Off + 8;
                    dataLayer.byteLength = appLen;
                    layers.append(dataLayer);
                }
                return layers;
            } else if (proto == 6 && l4Len >= 20) {
                // TCP Layer
                quint16 sPort = (static_cast<quint16>(l4[0]) << 8) | l4[1];
                quint16 dPort = (static_cast<quint16>(l4[2]) << 8) | l4[3];
                quint32 seq = (static_cast<quint32>(l4[4]) << 24) | (static_cast<quint32>(l4[5]) << 16) |
                              (static_cast<quint32>(l4[6]) << 8) | l4[7];
                quint32 ack = (static_cast<quint32>(l4[8]) << 24) | (static_cast<quint32>(l4[9]) << 16) |
                              (static_cast<quint32>(l4[10]) << 8) | l4[11];
                int tcpHdrLen = ((l4[12] >> 4) & 0x0F) * 4;
                if (tcpHdrLen < 20) tcpHdrLen = 20;
                uchar flags = l4[13];
                quint16 win = (static_cast<quint16>(l4[14]) << 8) | l4[15];
                quint16 tcpCsum = (static_cast<quint16>(l4[16]) << 8) | l4[17];
                QStringList fl;
                if (flags & 0x02) fl << "SYN";
                if (flags & 0x10) fl << "ACK";
                if (flags & 0x08) fl << "PSH";
                if (flags & 0x01) fl << "FIN";
                if (flags & 0x04) fl << "RST";
                if (flags & 0x20) fl << "URG";

                ProtocolLayerInfo tcpLayer;
                tcpLayer.title = "Transmission Control Protocol (TCP)";
                tcpLayer.summary = QString("Src Port: %1, Dst Port: %2, Flags: [%3]").arg(sPort).arg(dPort).arg(fl.join(", "));
                tcpLayer.byteOffset = l4Off;
                tcpLayer.byteLength = qMin(tcpHdrLen, l4Len);
                tcpLayer.fields.append({"Source Port", QString::number(sPort), l4Off, 2});
                tcpLayer.fields.append({"Destination Port", QString::number(dPort), l4Off + 2, 2});
                tcpLayer.fields.append({"Sequence Number", QString::number(seq), l4Off + 4, 4});
                tcpLayer.fields.append({"Acknowledgment Number", QString::number(ack), l4Off + 8, 4});
                tcpLayer.fields.append({"Header Length", QString("%1 bytes").arg(tcpHdrLen), l4Off + 12, 1});
                tcpLayer.fields.append({"Flags", QString("0x%1 [%2]").arg(flags, 2, 16, QLatin1Char('0')).arg(fl.join(", ")), l4Off + 13, 1});
                tcpLayer.fields.append({"Window Size", QString::number(win), l4Off + 14, 2});
                tcpLayer.fields.append({"Checksum", QString("0x%1").arg(tcpCsum, 4, 16, QLatin1Char('0')).toUpper(), l4Off + 16, 2});
                layers.append(tcpLayer);

                int appLen = l4Len - tcpHdrLen;
                if (appLen > 0) {
                    ProtocolLayerInfo dataLayer;
                    dataLayer.title = QString("Data (TCP 应用层净载荷 · %1 bytes)").arg(appLen);
                    dataLayer.summary = rawData.mid(l4Off + tcpHdrLen, qMin(24, appLen)).toHex(' ').toUpper();
                    dataLayer.byteOffset = l4Off + tcpHdrLen;
                    dataLayer.byteLength = appLen;
                    layers.append(dataLayer);
                }
                return layers;
            }
        }
    }

    // Layer 3: ARP
    if (etherType == 0x0806 && pLen >= 28) {
        quint16 op = (static_cast<quint16>(pData[6]) << 8) | pData[7];
        QString opDesc = (op == 1) ? "Request (1)" : (op == 2 ? "Reply (2)" : QString::number(op));
        QString sMac = formatMac(pData + 8);
        QString tMac = formatMac(pData + 18);

        ProtocolLayerInfo arpLayer;
        arpLayer.title = "Address Resolution Protocol (ARP)";
        arpLayer.summary = infoSummary;
        arpLayer.byteOffset = headerLength;
        arpLayer.byteLength = 28;
        arpLayer.fields.append({"Opcode", opDesc, headerLength + 6, 2});
        arpLayer.fields.append({"Sender MAC Address", sMac, headerLength + 8, 6});
        arpLayer.fields.append({"Sender IP Address", srcIp, headerLength + 14, 4});
        arpLayer.fields.append({"Target MAC Address", tMac, headerLength + 18, 6});
        arpLayer.fields.append({"Target IP Address", dstIp, headerLength + 24, 4});
        layers.append(arpLayer);
        return layers;
    }

    // Raw MAC / Unrecognized L2 Payload
    if (!payload.isEmpty()) {
        ProtocolLayerInfo rawLayer;
        rawLayer.title = QString("Data (纯 MAC 原始载荷 · %1 bytes)").arg(payload.size());
        rawLayer.summary = payload.left(24).toHex(' ').toUpper() + (payload.size() > 24 ? " ..." : "");
        rawLayer.byteOffset = headerLength;
        rawLayer.byteLength = payload.size();
        layers.append(rawLayer);
    }

    return layers;
}
