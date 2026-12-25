// Copyright (C) 2026 mhlicq <mhlicq@163.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "pcap_writer.h"
#include <QTextStream>
#include <QDateTime>

PcapWriter::PcapWriter()
    : m_bytesWritten(0)
{
}

PcapWriter::~PcapWriter()
{
    closeStream();
}

bool PcapWriter::saveToPcapFile(const QString &filePath, const QList<EthernetFrame> &frames, QString *outError)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (outError) *outError = file.errorString();
        return false;
    }

    // 1. Write Global Header
    PcapGlobalHeader gh;
    gh.magic_number  = 0xa1b2c3d4;
    gh.version_major = 2;
    gh.version_minor = 4;
    gh.thiszone      = 0;
    gh.sigfigs       = 0;
    gh.snaplen       = 65535;
    gh.network       = 1; // LINKTYPE_ETHERNET

    if (file.write(reinterpret_cast<const char*>(&gh), sizeof(gh)) != sizeof(gh)) {
        if (outError) *outError = "写入 PCAP 全局头部失败";
        return false;
    }

    // 2. Write each packet
    for (const EthernetFrame &f : frames) {
        if (f.rawData.isEmpty()) continue;

        PcapPacketHeader ph;
        ph.ts_sec = static_cast<quint32>(f.timestampSec);
        ph.ts_usec = static_cast<quint32>(f.timestampUsec);
        ph.incl_len = static_cast<quint32>(f.rawData.size());
        ph.orig_len = static_cast<quint32>(f.rawData.size());

        if (file.write(reinterpret_cast<const char*>(&ph), sizeof(ph)) != sizeof(ph)) {
            if (outError) *outError = "写入 PCAP 包头部失败";
            return false;
        }

        if (file.write(f.rawData.constData(), f.rawData.size()) != f.rawData.size()) {
            if (outError) *outError = "写入 PCAP 包数据失败";
            return false;
        }
    }

    file.flush();
    file.close();
    return true;
}

bool PcapWriter::saveToCsvFile(const QString &filePath, const QList<EthernetFrame> &frames, QString *outError)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        if (outError) *outError = file.errorString();
        return false;
    }

    QTextStream out(&file);
    out.setCodec("UTF-8");

    // CSV Header (with UTF-8 BOM for Excel)
    out << "\xEF\xBB\xBF";
    out << "No.,Time,Source MAC,Destination MAC,EtherType,Length,VLAN ID,Payload Hex\n";

    for (const EthernetFrame &f : frames) {
        QString payloadHex = f.payload.toHex(' ').toUpper();
        if (payloadHex.size() > 100) {
            payloadHex = payloadHex.left(100) + "...";
        }

        out << f.index << ","
            << "\"" << f.timeString << "\","
            << "\"" << f.srcMac << "\","
            << "\"" << f.dstMac << "\","
            << "\"" << f.etherTypeDesc << "\","
            << f.frameLength << ","
            << (f.hasVlan ? QString::number(f.vlanId) : "-") << ","
            << "\"" << payloadHex << "\"\n";
    }

    file.flush();
    file.close();
    return true;
}

bool PcapWriter::savePayloadToFile(const QString &filePath, const QList<EthernetFrame> &frames, bool rawBinary, QString *outError)
{
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (outError) *outError = file.errorString();
        return false;
    }

    if (rawBinary) {
        // Pure raw binary payload (strips Ethernet MAC header completely)
        for (const EthernetFrame &f : frames) {
            if (f.isValid && !f.payload.isEmpty()) {
                if (file.write(f.payload.constData(), f.payload.size()) != f.payload.size()) {
                    if (outError) *outError = "写入载荷二进制数据失败: " + file.errorString();
                    return false;
                }
            }
        }
    } else {
        // Formatted Text / Hex Dump
        QTextStream out(&file);
        out.setCodec("UTF-8");
        out << "// ========================================================\n";
        out << QString("// MAC 有效载荷数据导出 (已剥离 MAC 帧头) - 总报文数: %1\n").arg(frames.size());
        out << "// 导出时间: " << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss") << "\n";
        out << "// ========================================================\n\n";

        for (const EthernetFrame &f : frames) {
            if (!f.isValid || f.payload.isEmpty()) continue;
            out << QString("[Frame %1] 时间: %2 | 类型: %3 | 载荷长度: %4 字节\n")
                       .arg(f.index)
                       .arg(f.timeString)
                       .arg(f.etherTypeDesc)
                       .arg(f.payload.size());
            out << f.payload.toHex(' ').toUpper() << "\n\n";
        }
    }

    file.flush();
    file.close();
    return true;
}

bool PcapWriter::openStream(const QString &filePath, QString *outError)
{
    closeStream();

    m_file.setFileName(filePath);
    if (!m_file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (outError) *outError = m_file.errorString();
        return false;
    }

    // Write Global Header
    PcapGlobalHeader gh;
    gh.magic_number  = 0xa1b2c3d4;
    gh.version_major = 2;
    gh.version_minor = 4;
    gh.thiszone      = 0;
    gh.sigfigs       = 0;
    gh.snaplen       = 65535;
    gh.network       = 1; // LINKTYPE_ETHERNET

    qint64 written = m_file.write(reinterpret_cast<const char*>(&gh), sizeof(gh));
    if (written != sizeof(gh)) {
        if (outError) *outError = "写入 PCAP 全局头部失败";
        m_file.close();
        return false;
    }

    m_bytesWritten = sizeof(gh);
    return true;
}

bool PcapWriter::appendFrame(const EthernetFrame &frame)
{
    if (!m_file.isOpen() || frame.rawData.isEmpty()) {
        return false;
    }

    PcapPacketHeader ph;
    ph.ts_sec = static_cast<quint32>(frame.timestampSec);
    ph.ts_usec = static_cast<quint32>(frame.timestampUsec);
    ph.incl_len = static_cast<quint32>(frame.rawData.size());
    ph.orig_len = static_cast<quint32>(frame.rawData.size());

    qint64 hWritten = m_file.write(reinterpret_cast<const char*>(&ph), sizeof(ph));
    qint64 dWritten = m_file.write(frame.rawData.constData(), frame.rawData.size());

    if (hWritten == sizeof(ph) && dWritten == frame.rawData.size()) {
        m_bytesWritten += (sizeof(ph) + frame.rawData.size());
        return true;
    }
    return false;
}

void PcapWriter::closeStream()
{
    if (m_file.isOpen()) {
        m_file.flush();
        m_file.close();
    }
    m_bytesWritten = 0;
}

bool PcapWriter::isStreamOpen() const
{
    return m_file.isOpen();
}

qint64 PcapWriter::getStreamBytesWritten() const
{
    return m_bytesWritten;
}
