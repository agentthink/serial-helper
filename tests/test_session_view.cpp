#include "ui/SessionView.h"
#include "ui/ReceiveView.h"
#include "ui/SendView.h"
#include "ui/StatusBar.h"

#include <QApplication>
#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

#include <cassert>

namespace
{
QString configPath()
{
    return QCoreApplication::applicationDirPath() + QStringLiteral("/ComAssistant.json");
}

QJsonObject readConfig()
{
    QFile file(configPath());
    assert(file.open(QIODevice::ReadOnly | QIODevice::Text));

    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    assert(error.error == QJsonParseError::NoError);
    return document.object();
}
}

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QFile::remove(configPath());

    StatusBar statusBar;
    SessionView view(&statusBar);

    assert(view.sendView() != nullptr);
    assert(view.receiveView() != nullptr);
    assert(!view.openButtonText().isEmpty());
    assert(!view.sendView()->canSend());

    bool sent = false;
    QString sentText;
    bool sentAsHex = false;
    QObject::connect(view.sendView(), &SendView::sendRequested, &app, [&](const QString &text, bool isHex)
    {
        sent = true;
        sentText = text;
        sentAsHex = isHex;
    });

    view.sendView()->setCurrentText(QStringLiteral("AT"));
    view.sendView()->sendCurrent();
    assert(!sent);

    assert(QMetaObject::invokeMethod(&view, "onPortOpened", Qt::DirectConnection,
                                     Q_ARG(QString, QStringLiteral("COM_TEST"))));
    assert(view.sendView()->canSend());

    view.sendView()->sendCurrent();
    assert(sent);
    assert(sentText == QStringLiteral("AT"));
    assert(!sentAsHex);

    const QDateTime timestamp = QDateTime::fromString(QStringLiteral("2026-05-20T10:11:12.013"),
                                                      Qt::ISODateWithMs);
    const ReceivedFrame receivedFrame{QByteArray("OK", 2), timestamp, false};
    assert(QMetaObject::invokeMethod(&view, "onDataReceived", Qt::DirectConnection,
                                     Q_ARG(ReceivedFrame, receivedFrame)));
    assert(view.receiveView()->text().contains(QStringLiteral("[RX] OK"))
           || view.receiveView()->text().contains(QStringLiteral("[10:11:12.013] [RX] OK")));

    const SendFrame sentFrame{QByteArray("AT", 2), timestamp, false};
    assert(QMetaObject::invokeMethod(&view, "onDataSent", Qt::DirectConnection,
                                     Q_ARG(SendFrame, sentFrame)));
    assert(view.receiveView()->text().contains(QStringLiteral("[TX] AT"))
           || view.receiveView()->text().contains(QStringLiteral("[10:11:12.013] [TX] AT")));
    assert(statusBar.counterText().contains(QStringLiteral("2 B")));

    const QString serialError = QStringLiteral("无法打开串口：端口 COM_TEST");
    assert(QMetaObject::invokeMethod(&view, "onSerialError", Qt::DirectConnection,
                                     Q_ARG(QString, serialError)));
    assert(statusBar.currentMessage() == serialError);
    assert(view.receiveView()->text().contains(serialError));

    PortSettings settings;
    settings.portName = QStringLiteral("COM_TEST");
    settings.baudRate = 57600;
    settings.dataBits = QSerialPort::Data7;
    settings.stopBits = QSerialPort::TwoStop;
    settings.parity = QSerialPort::EvenParity;
    settings.flowControl = QSerialPort::SoftwareControl;
    view.setCurrentPortSettings(settings);
    view.saveSettings();

    const QJsonObject port = readConfig().value(QStringLiteral("port")).toObject();
    assert(port.value(QStringLiteral("portName")).toString() == QStringLiteral("COM_TEST"));
    assert(port.value(QStringLiteral("baudRate")).toInt() == 57600);
    assert(port.value(QStringLiteral("dataBits")).toInt() == int(QSerialPort::Data7));
    assert(port.value(QStringLiteral("stopBits")).toInt() == int(QSerialPort::TwoStop));
    assert(port.value(QStringLiteral("parity")).toString() == QStringLiteral("even"));
    assert(port.value(QStringLiteral("flowControl")).toInt() == int(QSerialPort::SoftwareControl));

    assert(QMetaObject::invokeMethod(&view, "onPortClosed", Qt::DirectConnection));
    assert(!view.sendView()->canSend());

    QFile::remove(configPath());
    return 0;
}
