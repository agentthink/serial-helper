#include "core/Configuration.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <gtest/gtest.h>

namespace
{
QString configPath()
{
    return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("ComAssistant.json"));
}

QJsonObject readConfig()
{
    QFile file(configPath());
    EXPECT_TRUE(file.open(QIODevice::ReadOnly | QIODevice::Text));

    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    EXPECT_EQ(error.error, QJsonParseError::NoError);
    EXPECT_TRUE(document.isObject());
    return document.object();
}
}

TEST(ConfigurationTest, PersistsUserSettingsToJson)
{
    QFile::remove(configPath());

    Configuration &configuration = Configuration::instance();

    PortSettings settings;
    settings.portName = QStringLiteral("COM7");
    settings.baudRate = 115200;
    settings.dataBits = QSerialPort::Data7;
    settings.stopBits = QSerialPort::TwoStop;
    settings.parity = QSerialPort::EvenParity;
    settings.flowControl = QSerialPort::HardwareControl;
    configuration.setPortSettings(settings);

    configuration.setHexMode(true);
    configuration.setShowTimestamp(false);
    configuration.setLineEnding(QStringLiteral("crlf"));
    configuration.setThemeName(QStringLiteral("light"));
    configuration.setWindowGeometry(QRect(10, 20, 800, 600));
    configuration.setWindowMaximized(true);
    configuration.setSplitterSizes({100, 200, 300});
    configuration.addSendHistory(QStringLiteral("first"));
    configuration.addSendHistory(QStringLiteral("second"));
    configuration.addSendHistory(QStringLiteral("first"));
    configuration.setQuickSendItems({{QStringLiteral("Ping"), QStringLiteral("70 69 6E 67"), true}});
    configuration.setAutoReplyRules({{true, QStringLiteral("OK"), false, QStringLiteral("next"), false, 100}});

    const QJsonObject root = readConfig();
    const QJsonObject port = root.value(QStringLiteral("port")).toObject();
    const QJsonArray quickSend = root.value(QStringLiteral("quickSend")).toArray();
    const QJsonObject quickSendItem = quickSend.at(0).toObject();
    EXPECT_EQ(port.value(QStringLiteral("portName")).toString(), QStringLiteral("COM7"));
    EXPECT_EQ(port.value(QStringLiteral("baudRate")).toInt(), 115200);
    EXPECT_EQ(port.value(QStringLiteral("dataBits")).toInt(), int(QSerialPort::Data7));
    EXPECT_EQ(port.value(QStringLiteral("stopBits")).toInt(), int(QSerialPort::TwoStop));
    EXPECT_EQ(port.value(QStringLiteral("parity")).toString(), QStringLiteral("even"));
    EXPECT_EQ(port.value(QStringLiteral("flowControl")).toInt(), int(QSerialPort::HardwareControl));
    ASSERT_EQ(quickSend.size(), 1);
    EXPECT_EQ(quickSendItem.value(QStringLiteral("name")).toString(), QStringLiteral("Ping"));
    EXPECT_EQ(quickSendItem.value(QStringLiteral("data")).toString(), QStringLiteral("70 69 6E 67"));
    EXPECT_TRUE(quickSendItem.value(QStringLiteral("hex")).toBool());

    EXPECT_EQ(configuration.portSettings().portName, QStringLiteral("COM7"));
    EXPECT_TRUE(configuration.isHexMode());
    EXPECT_FALSE(configuration.showTimestamp());
    EXPECT_EQ(configuration.lineEnding(), QStringLiteral("crlf"));
    EXPECT_EQ(configuration.themeName(), QStringLiteral("light"));
    EXPECT_EQ(configuration.windowGeometry(), QRect(10, 20, 800, 600));
    EXPECT_TRUE(configuration.isWindowMaximized());
    EXPECT_EQ(configuration.splitterSizes(), QList<int>({100, 200, 300}));
    EXPECT_EQ(configuration.sendHistory(), QStringList({QStringLiteral("first"), QStringLiteral("second")}));
    ASSERT_EQ(configuration.quickSendItems().size(), 1);
    EXPECT_EQ(configuration.quickSendItems().at(0).name, QStringLiteral("Ping"));
    EXPECT_EQ(configuration.quickSendItems().at(0).data, QStringLiteral("70 69 6E 67"));
    EXPECT_TRUE(configuration.quickSendItems().at(0).isHex);
    ASSERT_EQ(configuration.autoReplyRules().size(), 1);
    EXPECT_TRUE(configuration.autoReplyRules().at(0).enabled);
    EXPECT_EQ(configuration.autoReplyRules().at(0).matchText, QStringLiteral("OK"));
    EXPECT_EQ(configuration.autoReplyRules().at(0).replyText, QStringLiteral("next"));
    EXPECT_EQ(configuration.autoReplyRules().at(0).delayMs, 100);

    QFile::remove(configPath());
}
