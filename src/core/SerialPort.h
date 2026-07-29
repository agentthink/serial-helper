#pragma once

#include <QObject>
#include <QThread>

#include "core/SerialTypes.h"

class SerialWorker;

class SerialPort : public QObject
{
    Q_OBJECT

public:
    explicit SerialPort(QObject *parent = nullptr);
    ~SerialPort() override;

    SerialPort(const SerialPort &) = delete;
    SerialPort &operator=(const SerialPort &) = delete;

    void openPort(const PortSettings &settings);
    void closePort();
    void sendData(const QByteArray &data, bool isHex);
    bool isOpen() const;

signals:
    void openRequested(const PortSettings &settings);
    void closeRequested(bool userClosed);
    void sendRequested(const QByteArray &data, bool isHex);

    void dataReceived(const ReceivedFrame &frame);
    void dataSent(const SendFrame &frame);
    void errorOccurred(const QString &message);
    void portOpened(const QString &portName);
    void portClosed();
    void portDisconnected(const QString &message);
    void reconnectScheduled(int delayMs);
    void portRecovered(const QString &portName);

private:
    QThread m_thread;
    SerialWorker *m_worker = nullptr;
    bool m_isOpen = false;
};
