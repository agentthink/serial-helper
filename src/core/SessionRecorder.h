#pragma once

#include <QDateTime>
#include <QList>
#include <QString>

#include "core/SerialTypes.h"

enum class SessionEventDirection
{
    Rx,
    Tx
};

struct SessionRecordEvent
{
    SessionEventDirection direction = SessionEventDirection::Rx;
    QByteArray rawData;
    QDateTime timestamp;
    bool isHex = false;
};

class SessionRecorder
{
public:
    void start(const PortSettings &settings, const QString &scriptText);
    void stop();
    bool isRecording() const;
    void clear();

    void appendReceivedFrame(const ReceivedFrame &frame);
    void appendSentFrame(const SendFrame &frame);

    bool saveToPath(const QString &path, QString *errorMessage = nullptr) const;
    bool loadFromPath(const QString &path, QString *errorMessage = nullptr);

    PortSettings portSettings() const;
    QString scriptText() const;
    QList<SessionRecordEvent> events() const;

private:
    void appendEvent(SessionEventDirection direction, const QByteArray &data,
                     const QDateTime &timestamp, bool isHex);

    PortSettings m_portSettings;
    QString m_scriptText;
    QList<SessionRecordEvent> m_events;
    bool m_recording = false;
};

