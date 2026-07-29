#include "core/SessionRecorder.h"

#include <QDir>
#include <QFile>
#include <QSerialPort>

#include <gtest/gtest.h>

TEST(SessionRecorderTest, SavesAndLoadsSessionReplay)
{
    PortSettings settings;
    settings.portName = QStringLiteral("COM_TEST");
    settings.baudRate = 115200;
    settings.dataBits = QSerialPort::Data8;
    settings.stopBits = QSerialPort::OneStop;
    settings.parity = QSerialPort::NoParity;
    settings.flowControl = QSerialPort::NoFlowControl;

    SessionRecorder recorder;
    recorder.start(settings, QStringLiteral("console.log('session');"));
    EXPECT_TRUE(recorder.isRecording());

    const QDateTime timestamp = QDateTime::fromString(QStringLiteral("2026-05-29T10:00:00.123"),
                                                      Qt::ISODateWithMs);
    recorder.appendReceivedFrame({QByteArray("OK", 2), timestamp, false});
    recorder.appendSentFrame({QByteArray::fromHex("0103"), timestamp, true});
    recorder.stop();

    const QString path = QDir::temp().absoluteFilePath(QStringLiteral("comassistant-session-gtest.comsession"));
    QString errorMessage;
    ASSERT_TRUE(recorder.saveToPath(path, &errorMessage)) << errorMessage.toStdString();

    SessionRecorder loaded;
    ASSERT_TRUE(loaded.loadFromPath(path, &errorMessage)) << errorMessage.toStdString();
    EXPECT_EQ(loaded.portSettings().portName, QStringLiteral("COM_TEST"));
    EXPECT_TRUE(loaded.scriptText().contains(QStringLiteral("session")));
    ASSERT_EQ(loaded.events().size(), 2);
    EXPECT_EQ(loaded.events().at(0).direction, SessionEventDirection::Rx);
    EXPECT_EQ(loaded.events().at(0).rawData, QByteArray("OK", 2));
    EXPECT_EQ(loaded.events().at(1).direction, SessionEventDirection::Tx);
    EXPECT_EQ(loaded.events().at(1).rawData, QByteArray::fromHex("0103"));
    EXPECT_TRUE(loaded.events().at(1).isHex);

    QFile::remove(path);
}

