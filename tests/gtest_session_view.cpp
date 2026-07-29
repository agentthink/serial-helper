#include "ui/SessionView.h"
#include "ui/ReceiveView.h"
#include "ui/SendView.h"
#include "ui/StatusBar.h"

#include <QApplication>
#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

#include <gtest/gtest.h>

namespace
{
QString configPath()
{
    return QCoreApplication::applicationDirPath() + QStringLiteral("/ComAssistant.json");
}

QJsonObject readConfig()
{
    QFile file(configPath());
    EXPECT_TRUE(file.open(QIODevice::ReadOnly | QIODevice::Text));

    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    EXPECT_EQ(error.error, QJsonParseError::NoError);
    return document.object();
}
}

TEST(SessionViewTest, DrivesMainOfflineWorkflowAndPersistsSettings)
{
    QFile::remove(configPath());

    StatusBar statusBar;
    SessionView view(&statusBar);

    ASSERT_NE(view.sendView(), nullptr);
    ASSERT_NE(view.receiveView(), nullptr);
    EXPECT_FALSE(view.openButtonText().isEmpty());
    EXPECT_FALSE(view.sendView()->canSend());

    bool sent = false;
    QString sentText;
    bool sentAsHex = false;
    QObject::connect(view.sendView(), &SendView::sendRequested, qApp, [&](const QString &text, bool isHex)
    {
        sent = true;
        sentText = text;
        sentAsHex = isHex;
    });

    view.sendView()->setCurrentText(QStringLiteral("AT"));
    view.sendView()->sendCurrent();
    EXPECT_FALSE(sent);

    EXPECT_TRUE(QMetaObject::invokeMethod(&view, "onPortOpened", Qt::DirectConnection,
                                          Q_ARG(QString, QStringLiteral("COM_TEST"))));
    EXPECT_TRUE(view.sendView()->canSend());

    view.sendView()->sendCurrent();
    EXPECT_TRUE(sent);
    EXPECT_EQ(sentText, QStringLiteral("AT"));
    EXPECT_FALSE(sentAsHex);

    const QDateTime timestamp = QDateTime::fromString(QStringLiteral("2026-05-20T10:11:12.013"),
                                                      Qt::ISODateWithMs);
    const ReceivedFrame receivedFrame{QByteArray("OK", 2), timestamp, false};
    EXPECT_TRUE(QMetaObject::invokeMethod(&view, "onDataReceived", Qt::DirectConnection,
                                          Q_ARG(ReceivedFrame, receivedFrame)));
    EXPECT_TRUE(view.receiveView()->text().contains(QStringLiteral("[RX] OK"))
                || view.receiveView()->text().contains(QStringLiteral("[10:11:12.013] [RX] OK")));

    const SendFrame sentFrame{QByteArray("AT", 2), timestamp, false};
    EXPECT_TRUE(QMetaObject::invokeMethod(&view, "onDataSent", Qt::DirectConnection,
                                          Q_ARG(SendFrame, sentFrame)));
    EXPECT_TRUE(view.receiveView()->text().contains(QStringLiteral("[TX] AT"))
                || view.receiveView()->text().contains(QStringLiteral("[10:11:12.013] [TX] AT")));
    EXPECT_TRUE(statusBar.counterText().contains(QStringLiteral("2 B")));

    const QString serialError = QStringLiteral("无法打开串口：端口 COM_TEST");
    EXPECT_TRUE(QMetaObject::invokeMethod(&view, "onSerialError", Qt::DirectConnection,
                                          Q_ARG(QString, serialError)));
    EXPECT_EQ(statusBar.currentMessage(), serialError);
    EXPECT_TRUE(view.receiveView()->text().contains(serialError));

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
    EXPECT_EQ(port.value(QStringLiteral("portName")).toString(), QStringLiteral("COM_TEST"));
    EXPECT_EQ(port.value(QStringLiteral("baudRate")).toInt(), 57600);
    EXPECT_EQ(port.value(QStringLiteral("dataBits")).toInt(), int(QSerialPort::Data7));
    EXPECT_EQ(port.value(QStringLiteral("stopBits")).toInt(), int(QSerialPort::TwoStop));
    EXPECT_EQ(port.value(QStringLiteral("parity")).toString(), QStringLiteral("even"));
    EXPECT_EQ(port.value(QStringLiteral("flowControl")).toInt(), int(QSerialPort::SoftwareControl));

    EXPECT_TRUE(QMetaObject::invokeMethod(&view, "onPortClosed", Qt::DirectConnection));
    EXPECT_FALSE(view.sendView()->canSend());

    QFile::remove(configPath());
}

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
