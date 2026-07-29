#include "core/SerialPort.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QSerialPort>
#include <QThread>

#include <functional>

#include <gtest/gtest.h>

namespace
{
bool waitFor(const std::function<bool()> &condition, int timeoutMs = 5000)
{
    QElapsedTimer timer;
    timer.start();
    while (!condition() && timer.elapsed() < timeoutMs)
    {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        QThread::msleep(1);
    }
    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    return condition();
}

QByteArray payload100()
{
    QByteArray data;
    data.reserve(100);
    for (int i = 0; i < 100; ++i)
    {
        data.append(char(i));
    }
    return data;
}
}

TEST(SerialLoopbackTest, TransfersOneHundredBytesWhenLoopbackPortsAreProvided)
{
    const QString rxPort = qEnvironmentVariable("COM_ASSISTANT_LOOPBACK_RX");
    const QString txPort = qEnvironmentVariable("COM_ASSISTANT_LOOPBACK_TX");
    if (rxPort.isEmpty() || txPort.isEmpty())
    {
        GTEST_SKIP() << "Set COM_ASSISTANT_LOOPBACK_RX and COM_ASSISTANT_LOOPBACK_TX.";
    }

    SerialPort receiver;
    QByteArray received;
    QStringList errors;
    bool opened = false;

    QObject::connect(&receiver, &SerialPort::portOpened, qApp, [&](const QString &)
    {
        opened = true;
    });
    QObject::connect(&receiver, &SerialPort::dataReceived, qApp, [&](const ReceivedFrame &frame)
    {
        received.append(frame.rawData);
    });
    QObject::connect(&receiver, &SerialPort::errorOccurred, qApp, [&](const QString &message)
    {
        errors.append(message);
    });

    PortSettings settings;
    settings.portName = rxPort;
    settings.baudRate = 115200;
    receiver.openPort(settings);
    ASSERT_TRUE(waitFor([&]() { return opened || !errors.isEmpty(); }));
    ASSERT_TRUE(errors.isEmpty()) << errors.join(QStringLiteral("; ")).toStdString();

    QSerialPort writer;
    writer.setPortName(txPort);
    writer.setBaudRate(115200);
    writer.setDataBits(QSerialPort::Data8);
    writer.setStopBits(QSerialPort::OneStop);
    writer.setParity(QSerialPort::NoParity);
    writer.setFlowControl(QSerialPort::NoFlowControl);
    ASSERT_TRUE(writer.open(QIODevice::ReadWrite)) << writer.errorString().toStdString();

    const QByteArray payload = payload100();
    ASSERT_EQ(writer.write(payload), payload.size());
    ASSERT_TRUE(writer.waitForBytesWritten(3000));
    ASSERT_TRUE(waitFor([&]() { return received.size() >= payload.size(); }));
    EXPECT_EQ(received.left(payload.size()), payload);

    receiver.closePort();
    writer.close();
}
