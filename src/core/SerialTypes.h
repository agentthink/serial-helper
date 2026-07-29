#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QSerialPort>
#include <QString>

struct ReceivedFrame
{
    QByteArray rawData;
    QDateTime timestamp;
    bool isHex = false;
};

struct SendFrame
{
    QByteArray rawData;
    QDateTime timestamp;
    bool isHex = false;
};

struct PortSettings
{
    QString portName;
    qint32 baudRate = 115200;
    QSerialPort::DataBits dataBits = QSerialPort::Data8;
    QSerialPort::StopBits stopBits = QSerialPort::OneStop;
    QSerialPort::Parity parity = QSerialPort::NoParity;
    QSerialPort::FlowControl flowControl = QSerialPort::NoFlowControl;
};

