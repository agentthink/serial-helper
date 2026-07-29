#include "SerialPort.h"

#include <QSerialPort>
#include <QTimer>
#include <QMetaObject>

#include "util/Constants.h"

#include <atomic>

namespace
{
QString stopBitsText(QSerialPort::StopBits value)
{
    if (value == QSerialPort::OneAndHalfStop)
    {
        return QStringLiteral("1.5");
    }
    if (value == QSerialPort::TwoStop)
    {
        return QStringLiteral("2");
    }
    return QStringLiteral("1");
}

QString parityText(QSerialPort::Parity value)
{
    if (value == QSerialPort::EvenParity)
    {
        return QObject::tr("偶校验");
    }
    if (value == QSerialPort::OddParity)
    {
        return QObject::tr("奇校验");
    }
    if (value == QSerialPort::MarkParity)
    {
        return QObject::tr("标记");
    }
    if (value == QSerialPort::SpaceParity)
    {
        return QObject::tr("空格");
    }
    return QObject::tr("无校验");
}

QString flowControlText(QSerialPort::FlowControl value)
{
    if (value == QSerialPort::HardwareControl)
    {
        return QObject::tr("硬件流控");
    }
    if (value == QSerialPort::SoftwareControl)
    {
        return QObject::tr("软件流控");
    }
    return QObject::tr("无流控");
}

QString portSettingsSummary(const PortSettings &settings)
{
    return QObject::tr("端口 %1，波特率 %2，数据位 %3，停止位 %4，校验 %5，流控 %6")
        .arg(settings.portName)
        .arg(settings.baudRate)
        .arg(int(settings.dataBits))
        .arg(stopBitsText(settings.stopBits), parityText(settings.parity), flowControlText(settings.flowControl));
}
}

class SerialWorker : public QObject
{
    Q_OBJECT

public:
    explicit SerialWorker(QObject *parent = nullptr);

public slots:
    void openPort(const PortSettings &settings);
    void closePort(bool userClosed);
    void sendData(const QByteArray &data, bool isHex);

signals:
    void dataReceived(const ReceivedFrame &frame);
    void dataSent(const SendFrame &frame);
    void errorOccurred(const QString &message);
    void portOpened(const QString &portName);
    void portClosed();
    void portDisconnected(const QString &message);
    void reconnectScheduled(int delayMs);
    void portRecovered(const QString &portName);

private slots:
    void onReadyRead();
    void readPendingData();
    void onErrorOccurred(QSerialPort::SerialPortError error);
    void retryOpenPort();

private:
    bool createAndOpenPort(bool isRecovery);
    void destroyPort();

    QSerialPort *m_serialPort = nullptr;
    QTimer *m_reconnectTimer = nullptr;
    PortSettings m_settings;
    bool m_readScheduled = false;
    std::atomic<bool> m_userClosed = true;
    int m_reconnectDelayMs = 1000;
};

SerialWorker::SerialWorker(QObject *parent)
    : QObject(parent)
{
    m_reconnectTimer = new QTimer(this);
    m_reconnectTimer->setSingleShot(true);
    connect(m_reconnectTimer, &QTimer::timeout, this, &SerialWorker::retryOpenPort);
}

void SerialWorker::openPort(const PortSettings &settings)
{
    m_reconnectTimer->stop();
    destroyPort();
    m_userClosed.store(false);
    m_settings = settings;
    m_reconnectDelayMs = 1000;
    createAndOpenPort(false);
}

bool SerialWorker::createAndOpenPort(bool isRecovery)
{
    m_serialPort = new QSerialPort(this);
    m_serialPort->setPortName(m_settings.portName);
    m_serialPort->setBaudRate(m_settings.baudRate);
    m_serialPort->setDataBits(m_settings.dataBits);
    m_serialPort->setStopBits(m_settings.stopBits);
    m_serialPort->setParity(m_settings.parity);
    m_serialPort->setFlowControl(m_settings.flowControl);

    connect(m_serialPort, &QSerialPort::readyRead, this, &SerialWorker::onReadyRead);
    connect(m_serialPort, &QSerialPort::errorOccurred, this, &SerialWorker::onErrorOccurred);

    if (!m_serialPort->open(QIODevice::ReadWrite))
    {
        const QString message = tr("无法打开串口：%1。系统返回：%2")
            .arg(portSettingsSummary(m_settings), m_serialPort->errorString());
        destroyPort();
        if (isRecovery && !m_userClosed.load())
        {
            emit errorOccurred(message);
            m_reconnectTimer->start(m_reconnectDelayMs);
            emit reconnectScheduled(m_reconnectDelayMs);
            m_reconnectDelayMs = qMin(m_reconnectDelayMs * 2, 30000);
        }
        else
        {
            emit errorOccurred(message);
        }
        return false;
    }

    if (isRecovery)
    {
        m_reconnectDelayMs = 1000;
        emit portRecovered(m_settings.portName);
    }
    emit portOpened(m_settings.portName);
    return true;
}

void SerialWorker::closePort(bool userClosed)
{
    m_userClosed.store(userClosed);
    m_reconnectTimer->stop();
    destroyPort();
    emit portClosed();
}

void SerialWorker::sendData(const QByteArray &data, bool isHex)
{
    if (m_serialPort == nullptr || !m_serialPort->isOpen())
    {
        emit errorOccurred(tr("串口未打开，无法发送数据"));
        return;
    }

    const qint64 written = m_serialPort->write(data);
    if (written < 0)
    {
        emit errorOccurred(tr("发送失败：%1").arg(m_serialPort->errorString()));
        return;
    }
    if (written != data.size())
    {
        emit errorOccurred(tr("发送不完整：计划 %1 字节，实际写入 %2 字节")
            .arg(data.size())
            .arg(written));
        return;
    }

    m_serialPort->flush();
    emit dataSent({data, QDateTime::currentDateTime(), isHex});
}

void SerialWorker::onReadyRead()
{
    if (m_readScheduled)
    {
        return;
    }

    m_readScheduled = true;
    QTimer::singleShot(Constants::READ_COALESCE_MS, this, &SerialWorker::readPendingData);
}

void SerialWorker::readPendingData()
{
    m_readScheduled = false;
    if (m_serialPort == nullptr)
    {
        return;
    }

    QByteArray data;
    while (m_serialPort->bytesAvailable() > 0)
    {
        data.append(m_serialPort->readAll());
    }

    if (!data.isEmpty())
    {
        emit dataReceived({data, QDateTime::currentDateTime(), false});
    }
}

void SerialWorker::onErrorOccurred(QSerialPort::SerialPortError error)
{
    if (error != QSerialPort::ResourceError || m_serialPort == nullptr || m_userClosed.load())
    {
        return;
    }

    const QString message = tr("串口已断开：%1").arg(m_serialPort->errorString());
    destroyPort();
    emit portDisconnected(message);
    m_reconnectTimer->start(m_reconnectDelayMs);
    emit reconnectScheduled(m_reconnectDelayMs);
    m_reconnectDelayMs = qMin(m_reconnectDelayMs * 2, 30000);
}

void SerialWorker::retryOpenPort()
{
    if (m_userClosed.load())
    {
        return;
    }

    createAndOpenPort(true);
}

void SerialWorker::destroyPort()
{
    if (m_serialPort == nullptr)
    {
        return;
    }

    if (m_serialPort->isOpen())
    {
        m_serialPort->close();
    }
    m_serialPort->deleteLater();
    m_serialPort = nullptr;
}

SerialPort::SerialPort(QObject *parent)
    : QObject(parent)
{
    m_worker = new SerialWorker();
    m_worker->moveToThread(&m_thread);

    connect(&m_thread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(this, &SerialPort::openRequested, m_worker, &SerialWorker::openPort, Qt::QueuedConnection);
    connect(this, &SerialPort::closeRequested, m_worker, &SerialWorker::closePort, Qt::QueuedConnection);
    connect(this, &SerialPort::sendRequested, m_worker, &SerialWorker::sendData, Qt::QueuedConnection);
    connect(m_worker, &SerialWorker::dataReceived, this, &SerialPort::dataReceived, Qt::QueuedConnection);
    connect(m_worker, &SerialWorker::dataSent, this, &SerialPort::dataSent, Qt::QueuedConnection);
    connect(m_worker, &SerialWorker::errorOccurred, this, &SerialPort::errorOccurred, Qt::QueuedConnection);
    connect(m_worker, &SerialWorker::portOpened, this, [this](const QString &portName)
    {
        m_isOpen = true;
        emit portOpened(portName);
    }, Qt::QueuedConnection);
    connect(m_worker, &SerialWorker::portClosed, this, [this]()
    {
        m_isOpen = false;
        emit portClosed();
    }, Qt::QueuedConnection);
    connect(m_worker, &SerialWorker::portDisconnected, this, [this](const QString &message)
    {
        m_isOpen = false;
        emit portDisconnected(message);
    }, Qt::QueuedConnection);
    connect(m_worker, &SerialWorker::reconnectScheduled, this, &SerialPort::reconnectScheduled, Qt::QueuedConnection);
    connect(m_worker, &SerialWorker::portRecovered, this, &SerialPort::portRecovered, Qt::QueuedConnection);

    m_thread.start();
}

SerialPort::~SerialPort()
{
    QMetaObject::invokeMethod(m_worker, "closePort", Qt::BlockingQueuedConnection, Q_ARG(bool, true));
    m_thread.quit();
    if (!m_thread.wait(Constants::SERIAL_CLOSE_TIMEOUT_MS))
    {
        m_thread.terminate();
        m_thread.wait();
    }
}

void SerialPort::openPort(const PortSettings &settings)
{
    emit openRequested(settings);
}

void SerialPort::closePort()
{
    emit closeRequested(true);
}

void SerialPort::sendData(const QByteArray &data, bool isHex)
{
    emit sendRequested(data, isHex);
}

bool SerialPort::isOpen() const
{
    return m_isOpen;
}

#include "SerialPort.moc"
