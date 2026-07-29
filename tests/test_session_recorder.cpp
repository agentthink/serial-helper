#include "core/SessionRecorder.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSerialPort>

#include <cassert>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    PortSettings settings;
    settings.portName = QStringLiteral("COM_TEST");
    settings.baudRate = 115200;
    settings.dataBits = QSerialPort::Data8;
    settings.stopBits = QSerialPort::OneStop;
    settings.parity = QSerialPort::NoParity;
    settings.flowControl = QSerialPort::NoFlowControl;

    SessionRecorder recorder;
    recorder.start(settings, QStringLiteral("console.log('session');"));
    assert(recorder.isRecording());

    const QDateTime timestamp = QDateTime::fromString(QStringLiteral("2026-05-29T10:00:00.123"),
                                                      Qt::ISODateWithMs);
    recorder.appendReceivedFrame({QByteArray("OK", 2), timestamp, false});
    recorder.appendSentFrame({QByteArray::fromHex("0103"), timestamp, true});
    recorder.stop();
    assert(!recorder.isRecording());

    const QString path = QDir::temp().absoluteFilePath(QStringLiteral("comassistant-session-test.comsession"));
    QString errorMessage;
    assert(recorder.saveToPath(path, &errorMessage));

    SessionRecorder loaded;
    assert(loaded.loadFromPath(path, &errorMessage));
    assert(loaded.portSettings().portName == QStringLiteral("COM_TEST"));
    assert(loaded.scriptText().contains(QStringLiteral("session")));
    assert(loaded.events().size() == 2);
    assert(loaded.events().at(0).direction == SessionEventDirection::Rx);
    assert(loaded.events().at(0).rawData == QByteArray("OK", 2));
    assert(loaded.events().at(1).direction == SessionEventDirection::Tx);
    assert(loaded.events().at(1).rawData == QByteArray::fromHex("0103"));
    assert(loaded.events().at(1).isHex);

    QFile::remove(path);
    return 0;
}

