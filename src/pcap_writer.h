// Copyright (C) 2026 mhlicq <mhlicq@163.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PCAP_WRITER_H
#define PCAP_WRITER_H

#include <QString>
#include <QByteArray>
#include <QFile>
#include <QList>
#include "ethernet_frame.h"

// PCAP Global Header (24 bytes)
#pragma pack(push, 1)
struct PcapGlobalHeader {
    quint32 magic_number;  // 0xa1b2c3d4
    quint16 version_major; // 2
    quint16 version_minor; // 4
    qint32  thiszone;      // GMT to local correction
    quint32 sigfigs;       // accuracy of timestamps
    quint32 snaplen;       // max length of captured packets, in octets
    quint32 network;       // data link type (1 = LINKTYPE_ETHERNET)
};

// PCAP Packet Header (16 bytes)
struct PcapPacketHeader {
    quint32 ts_sec;   // timestamp seconds
    quint32 ts_usec;  // timestamp microseconds
    quint32 incl_len; // number of octets of packet saved in file
    quint32 orig_len; // actual length of packet
};
#pragma pack(pop)

class PcapWriter
{
public:
    PcapWriter();
    ~PcapWriter();

    // Export a list of frames to a .pcap file
    static bool saveToPcapFile(const QString &filePath, const QList<EthernetFrame> &frames, QString *outError = nullptr);

    // Export a list of frames to CSV file
    static bool saveToCsvFile(const QString &filePath, const QList<EthernetFrame> &frames, QString *outError = nullptr);

    // Export raw effective payload data (strip Ethernet MAC header)
    static bool savePayloadToFile(const QString &filePath, const QList<EthernetFrame> &frames, bool rawBinary, QString *outError = nullptr);

    // Streaming writer for live disk logging
    bool openStream(const QString &filePath, QString *outError = nullptr);
    bool appendFrame(const EthernetFrame &frame);
    void closeStream();
    bool isStreamOpen() const;
    qint64 getStreamBytesWritten() const;

private:
    QFile m_file;
    qint64 m_bytesWritten;
};

#endif // PCAP_WRITER_H
