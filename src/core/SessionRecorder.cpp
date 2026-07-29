#include "SessionRecorder.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSerialPort>

namespace
{
QString parityToString(QSerialPort::Parity parity)
{
    if (parity == QSerialPort::EvenParity)
    {
        return QStringLiteral("even");
    }
    if (parity == QSerialPort::OddParity)
    {
        return QStringLiteral("odd");
    }
    if (parity == QSerialPort::MarkParity)
    {
        return QStringLiteral("mark");
    }
    if (parity == QSerialPort::SpaceParity)
    {
        return QStringLiteral("space");
    }
    return QStringLiteral("none");
}

QSerialPort::Parity parityFromString(const QString &value)
{
    if (value == QStringLiteral("even"))
    {
        return QSerialPort::EvenParity;
    }
    if (value == QStringLiteral("odd"))
    {
        return QSerialPort::OddParity;
    }
    if (value == QStringLiteral("mark"))
    {
        return QSerialPort::MarkParity;
    }
    if (value == QStringLiteral("space"))
    {
        return QSerialPort::SpaceParity;
    }
    return QSerialPort::NoParity;
}

QJsonObject settingsToJson(const PortSettings &settings)
{
    QJsonObject object;
    object.insert(QStringLiteral("portName"), settings.portName);
    object.insert(QStringLiteral("baudRate"), settings.baudRate);
    object.insert(QStringLiteral("dataBits"), int(settings.dataBits));
    object.insert(QStringLiteral("stopBits"), int(settings.stopBits));
    object.insert(QStringLiteral("parity"), parityToString(settings.parity));
    object.insert(QStringLiteral("flowControl"), int(settings.flowControl));
    return object;
}

PortSettings settingsFromJson(const QJsonObject &object)
{
    PortSettings settings;
    settings.portName = object.value(QStringLiteral("portName")).toString();
    settings.baudRate = object.value(QStringLiteral("baudRate")).toInt(115200);
    settings.dataBits = QSerialPort::DataBits(object.value(QStringLiteral("dataBits")).toInt(8));
    settings.stopBits = QSerialPort::StopBits(object.value(QStringLiteral("stopBits")).toInt(1));
    settings.parity = parityFromString(object.value(QStringLiteral("parity")).toString());
    settings.flowControl = QSerialPort::FlowControl(object.value(QStringLiteral("flowControl")).toInt(0));
    return settings;
}

QString directionToString(SessionEventDirection direction)
{
    return direction == SessionEventDirection::Rx ? QStringLiteral("rx") : QStringLiteral("tx");
}

SessionEventDirection directionFromString(const QString &value)
{
    return value == QStringLiteral("tx") ? SessionEventDirection::Tx : SessionEventDirection::Rx;
}
}

void SessionRecorder::start(const PortSettings &settings, const QString &scriptText)
{
    clear();
    m_portSettings = settings;
    m_scriptText = scriptText;
    m_recording = true;
}

void SessionRecorder::stop()
{
    m_recording = false;
}

bool SessionRecorder::isRecording() const
{
    return m_recording;
}

void SessionRecorder::clear()
{
    m_events.clear();
    m_scriptText.clear();
    m_recording = false;
}

void SessionRecorder::appendReceivedFrame(const ReceivedFrame &frame)
{
    appendEvent(SessionEventDirection::Rx, frame.rawData, frame.timestamp, frame.isHex);
}

void SessionRecorder::appendSentFrame(const SendFrame &frame)
{
    appendEvent(SessionEventDirection::Tx, frame.rawData, frame.timestamp, frame.isHex);
}

bool SessionRecorder::saveToPath(const QString &path, QString *errorMessage) const
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = file.errorString();
        }
        return false;
    }

    QJsonArray events;
    for (const SessionRecordEvent &event : m_events)
    {
        QJsonObject item;
        item.insert(QStringLiteral("direction"), directionToString(event.direction));
        item.insert(QStringLiteral("timestamp"), event.timestamp.toString(Qt::ISODateWithMs));
        item.insert(QStringLiteral("hex"), event.isHex);
        item.insert(QStringLiteral("data"), QString::fromLatin1(event.rawData.toHex(' ').toUpper()));
        events.append(item);
    }

    QJsonObject root;
    root.insert(QStringLiteral("format"), QStringLiteral("ComAssistantSession"));
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("savedAt"), QDateTime::currentDateTime().toString(Qt::ISODateWithMs));
    root.insert(QStringLiteral("port"), settingsToJson(m_portSettings));
    root.insert(QStringLiteral("script"), m_scriptText);
    root.insert(QStringLiteral("events"), events);
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return true;
}

bool SessionRecorder::loadFromPath(const QString &path, QString *errorMessage)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = file.errorString();
        }
        return false;
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = parseError.errorString();
        }
        return false;
    }

    clear();
    const QJsonObject root = document.object();
    m_portSettings = settingsFromJson(root.value(QStringLiteral("port")).toObject());
    m_scriptText = root.value(QStringLiteral("script")).toString();
    for (const QJsonValue &value : root.value(QStringLiteral("events")).toArray())
    {
        const QJsonObject item = value.toObject();
        appendEvent(directionFromString(item.value(QStringLiteral("direction")).toString()),
                    QByteArray::fromHex(item.value(QStringLiteral("data")).toString().toLatin1()),
                    QDateTime::fromString(item.value(QStringLiteral("timestamp")).toString(), Qt::ISODateWithMs),
                    item.value(QStringLiteral("hex")).toBool());
    }
    return true;
}

PortSettings SessionRecorder::portSettings() const
{
    return m_portSettings;
}

QString SessionRecorder::scriptText() const
{
    return m_scriptText;
}

QList<SessionRecordEvent> SessionRecorder::events() const
{
    return m_events;
}

void SessionRecorder::appendEvent(SessionEventDirection direction, const QByteArray &data,
                                  const QDateTime &timestamp, bool isHex)
{
    m_events.append({direction, data, timestamp, isHex});
}

