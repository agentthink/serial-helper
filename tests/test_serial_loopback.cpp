#include "core/SerialPort.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QSerialPort>
#include <QThread>

#include <cassert>
#include <functional>
#include <iostream>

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

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    const QString rxPort = qEnvironmentVariable("COM_ASSISTANT_LOOPBACK_RX");
    const QString txPort = qEnvironmentVariable("COM_ASSISTANT_LOOPBACK_TX");
    if (rxPort.isEmpty() || txPort.isEmpty())
    {
        std::cout << "Loopback test skipped: set COM_ASSISTANT_LOOPBACK_RX and COM_ASSISTANT_LOOPBACK_TX.\n";
        return 0;
    }

    SerialPort receiver;
    QByteArray received;
    QStringList errors;
    bool opened = false;

    QObject::connect(&receiver, &SerialPort::portOpened, &app, [&](const QString &)
    {
        opened = true;
    });
    QObject::connect(&receiver, &SerialPort::dataReceived, &app, [&](const ReceivedFrame &frame)
    {
        received.append(frame.rawData);
    });
    QObject::connect(&receiver, &SerialPort::errorOccurred, &app, [&](const QString &message)
    {
        errors.append(message);
    });

    PortSettings settings;
    settings.portName = rxPort;
    settings.baudRate = 115200;
    receiver.openPort(settings);
    assert(waitFor([&]() { return opened || !errors.isEmpty(); }));
    assert(errors.isEmpty());

    QSerialPort writer;
    writer.setPortName(txPort);
    writer.setBaudRate(115200);
    writer.setDataBits(QSerialPort::Data8);
    writer.setStopBits(QSerialPort::OneStop);
    writer.setParity(QSerialPort::NoParity);
    writer.setFlowControl(QSerialPort::NoFlowControl);
    assert(writer.open(QIODevice::ReadWrite));

    const QByteArray payload = payload100();
    assert(writer.write(payload) == payload.size());
    assert(writer.waitForBytesWritten(3000));
    assert(waitFor([&]() { return received.size() >= payload.size(); }));
    assert(received.left(payload.size()) == payload);

    receiver.closePort();
    writer.close();
    return 0;
}
