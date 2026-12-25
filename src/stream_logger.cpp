// Copyright (C) 2026 mhlicq <mhlicq@163.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "stream_logger.h"
#include <QDateTime>
#include <QFileInfo>
#include <QDir>
#include <QDebug>

StreamLogger::StreamLogger(QObject *parent)
    : QThread(parent)
    , m_running(false)
    , m_format(LogFormat_PayloadDat)
    , m_writtenPackets(0)
    , m_writtenBytes(0)
{
}

StreamLogger::~StreamLogger()
{
    stopLogging();
}

bool StreamLogger::startLogging(const QString &filePath, LogFormat format, QString *outError)
{
    if (isRunning()) {
        stopLogging();
    }

    QFileInfo fi(filePath);
    QDir dir = fi.dir();
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    // Test file openability
    QFile testFile(filePath);
    if (!testFile.open(QIODevice::WriteOnly | QIODevice::Append)) {
        if (outError) {
            *outError = QString("无法打开或创建日志文件: %1\n原因: %2").arg(filePath, testFile.errorString());
        }
        return false;
    }
    testFile.close();

    {
        QMutexLocker locker(&m_mutex);
        m_filePath = filePath;
        m_format = format;
        m_writtenPackets = 0;
        m_writtenBytes = 0;
        m_queue.clear();
        m_running = true;
    }

    start(QThread::HighPriority);
    emit logStarted(m_filePath);
    return true;
}

void StreamLogger::stopLogging()
{
    {
        QMutexLocker locker(&m_mutex);
        if (!m_running) return;
        m_running = false;
        m_cond.wakeAll();
    }

    wait(5000);
}

bool StreamLogger::isLogging() const
{
    QMutexLocker locker(&m_mutex);
    return m_running;
}

void StreamLogger::enqueueFrame(const EthernetFrame &frame)
{
    QMutexLocker locker(&m_mutex);
    if (!m_running) return;
    m_queue.enqueue(frame);
    m_cond.wakeOne();
}

void StreamLogger::enqueueFrames(const QList<EthernetFrame> &frames)
{
    QMutexLocker locker(&m_mutex);
    if (!m_running || frames.isEmpty()) return;
    for (const EthernetFrame &f : frames) {
        m_queue.enqueue(f);
    }
    m_cond.wakeOne();
}

void StreamLogger::getStats(quint64 &outPackets, quint64 &outBytes) const
{
    QMutexLocker locker(&m_mutex);
    outPackets = m_writtenPackets;
    outBytes = m_writtenBytes;
}

QString StreamLogger::filePath() const
{
    QMutexLocker locker(&m_mutex);
    return m_filePath;
}

LogFormat StreamLogger::format() const
{
    QMutexLocker locker(&m_mutex);
    return m_format;
}

void StreamLogger::run()
{
    QFile file(m_filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append)) {
        emit logError(QString("后台写盘线程无法打开文件: %1").arg(file.errorString()));
        return;
    }

    // If writing PCAP and file is newly created / empty, write global 24-byte PCAP header
    if (m_format == LogFormat_FullPcap && file.size() == 0) {
        PcapGlobalHeader gh;
        gh.magic_number = 0xa1b2c3d4;
        gh.version_major = 2;
        gh.version_minor = 4;
        gh.thiszone = 0;
        gh.sigfigs = 0;
        gh.snaplen = 65535;
        gh.network = 1; // LINKTYPE_ETHERNET

        file.write(reinterpret_cast<const char*>(&gh), sizeof(PcapGlobalHeader));
        {
            QMutexLocker locker(&m_mutex);
            m_writtenBytes += sizeof(PcapGlobalHeader);
        }
        file.flush();
    }

    QList<EthernetFrame> localBatch;
    localBatch.reserve(512);

    int unwrittenBatches = 0;

    while (true) {
        {
            QMutexLocker locker(&m_mutex);
            while (m_queue.isEmpty() && m_running) {
                m_cond.wait(&m_mutex, 100);
            }

            if (m_queue.isEmpty() && !m_running) {
                break; // Fully drained and requested stop
            }

            // Drain current queue into localBatch
            while (!m_queue.isEmpty()) {
                localBatch.append(m_queue.dequeue());
                if (localBatch.size() >= 1000) break;
            }
        }

        if (!localBatch.isEmpty()) {
            quint64 batchPackets = 0;
            quint64 batchBytes = 0;

            for (const EthernetFrame &frame : localBatch) {
                switch (m_format) {
                case LogFormat_PayloadDat: {
                    if (!frame.payload.isEmpty()) {
                        qint64 bytes = file.write(frame.payload);
                        if (bytes > 0) batchBytes += bytes;
                    }
                    batchPackets++;
                    break;
                }
                case LogFormat_PayloadHexTxt: {
                    if (!frame.payload.isEmpty()) {
                        QByteArray hexLine = frame.payload.toHex(' ').toUpper();
                        hexLine.append('\n');
                        qint64 bytes = file.write(hexLine);
                        if (bytes > 0) batchBytes += bytes;
                    }
                    batchPackets++;
                    break;
                }
                case LogFormat_FullPcap: {
                    PcapPacketHeader pktHdr;
                    pktHdr.ts_sec = static_cast<quint32>(frame.timestampSec);
                    pktHdr.ts_usec = static_cast<quint32>(frame.timestampUsec);
                    pktHdr.incl_len = static_cast<quint32>(frame.rawData.size());
                    pktHdr.orig_len = static_cast<quint32>(frame.rawData.size());

                    qint64 hBytes = file.write(reinterpret_cast<const char*>(&pktHdr), sizeof(PcapPacketHeader));
                    qint64 dBytes = file.write(frame.rawData);
                    if (hBytes > 0) batchBytes += hBytes;
                    if (dBytes > 0) batchBytes += dBytes;
                    batchPackets++;
                    break;
                }
                }
            }

            localBatch.clear();

            {
                QMutexLocker locker(&m_mutex);
                m_writtenPackets += batchPackets;
                m_writtenBytes += batchBytes;
            }

            unwrittenBatches++;
            if (unwrittenBatches >= 10) {
                file.flush();
                unwrittenBatches = 0;
            }
        }
    }

    file.flush();
    file.close();

    quint64 totalPackets = 0;
    quint64 totalBytes = 0;
    getStats(totalPackets, totalBytes);
    emit logStopped(totalPackets, totalBytes);
}
