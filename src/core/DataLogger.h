#pragma once

#include <QDate>
#include <QFile>
#include <QObject>
#include <QTextStream>

#include "core/SerialTypes.h"
#include "util/Constants.h"

class DataLogger : public QObject
{
    Q_OBJECT

public:
    explicit DataLogger(QObject *parent = nullptr, qint64 rotateBytes = Constants::LOG_ROTATE_BYTES);
    ~DataLogger() override;

    void setEnabled(bool enabled);
    bool isEnabled() const;
    QString currentFilePath() const;
    qint64 currentFileSize() const;
    qint64 dailyBytesWritten() const;

public slots:
    void appendReceivedFrame(const ReceivedFrame &frame);
    void appendSentFrame(const SendFrame &frame);

signals:
    void statusChanged(const QString &message);

private:
    void resetDailyStateIfNeeded(const QDate &today);
    bool ensureOpen();
    bool openLogFile(const QDate &today);
    void writeHeaderIfEmpty();
    bool canWrite(qint64 nextBytes);
    void appendFrame(const QString &direction, const QByteArray &data, const QDateTime &timestamp);
    void closeCurrentFile();
    void rotateIfNeeded();

    QFile m_file;
    QTextStream m_stream;
    QDate m_logDate;
    bool m_enabled = true;
    bool m_dailyLimitReached = false;
    qint64 m_dailyBytesWritten = 0;
    qint64 m_rotateBytes = Constants::LOG_ROTATE_BYTES;
};
