// Copyright (C) 2026 mhlicq <mhlicq@163.com>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef STREAM_LOGGER_H
#define STREAM_LOGGER_H

#include <QThread>
#include <QMutex>
#include <QWaitCondition>
#include <QQueue>
#include <QFile>
#include <QString>
#include <QByteArray>
#include "ethernet_frame.h"
#include "pcap_writer.h"

enum LogFormat {
    LogFormat_PayloadDat = 0,    // 仅有效载荷纯二进制 (.dat)
    LogFormat_PayloadHexTxt = 1, // 仅有效载荷 ASCII Hex 格式 (.txt)
    LogFormat_FullPcap = 2       // 完整原始报文标准抓包文件 (.pcap)
};

class StreamLogger : public QThread
{
    Q_OBJECT
public:
    explicit StreamLogger(QObject *parent = nullptr);
    ~StreamLogger() override;

    bool startLogging(const QString &filePath, LogFormat format, QString *outError = nullptr);
    void stopLogging();
    bool isLogging() const;

    void enqueueFrame(const EthernetFrame &frame);
    void enqueueFrames(const QList<EthernetFrame> &frames);

    void getStats(quint64 &outPackets, quint64 &outBytes) const;
    QString filePath() const;
    LogFormat format() const;

signals:
    void logStarted(const QString &filePath);
    void logStopped(quint64 totalPackets, quint64 totalBytes);
    void logError(const QString &errorMsg);

protected:
    void run() override;

private:
    mutable QMutex m_mutex;
    QWaitCondition m_cond;
    QQueue<EthernetFrame> m_queue;

    bool m_running;
    QString m_filePath;
    LogFormat m_format;

    quint64 m_writtenPackets;
    quint64 m_writtenBytes;
};

#endif // STREAM_LOGGER_H
