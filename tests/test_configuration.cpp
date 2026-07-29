#include "core/Configuration.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <cassert>

namespace
{
QString configPath()
{
    return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("ComAssistant.json"));
}

QJsonObject readConfig()
{
    QFile file(configPath());
    assert(file.open(QIODevice::ReadOnly | QIODevice::Text));

    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    assert(error.error == QJsonParseError::NoError);
    assert(document.isObject());
    return document.object();
}
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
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
    assert(port.value(QStringLiteral("portName")).toString() == QStringLiteral("COM7"));
    assert(port.value(QStringLiteral("baudRate")).toInt() == 115200);
    assert(port.value(QStringLiteral("dataBits")).toInt() == int(QSerialPort::Data7));
    assert(port.value(QStringLiteral("stopBits")).toInt() == int(QSerialPort::TwoStop));
    assert(port.value(QStringLiteral("parity")).toString() == QStringLiteral("even"));
    assert(port.value(QStringLiteral("flowControl")).toInt() == int(QSerialPort::HardwareControl));
    assert(quickSend.size() == 1);
    assert(quickSendItem.value(QStringLiteral("name")).toString() == QStringLiteral("Ping"));
    assert(quickSendItem.value(QStringLiteral("data")).toString() == QStringLiteral("70 69 6E 67"));
    assert(quickSendItem.value(QStringLiteral("hex")).toBool() == true);

    assert(configuration.portSettings().portName == QStringLiteral("COM7"));
    assert(configuration.isHexMode());
    assert(!configuration.showTimestamp());
    assert(configuration.lineEnding() == QStringLiteral("crlf"));
    assert(configuration.themeName() == QStringLiteral("light"));
    assert(configuration.windowGeometry() == QRect(10, 20, 800, 600));
    assert(configuration.isWindowMaximized());
    assert(configuration.splitterSizes() == QList<int>({100, 200, 300}));
    assert(configuration.sendHistory() == QStringList({QStringLiteral("first"), QStringLiteral("second")}));
    assert(configuration.quickSendItems().size() == 1);
    assert(configuration.quickSendItems().at(0).name == QStringLiteral("Ping"));
    assert(configuration.quickSendItems().at(0).data == QStringLiteral("70 69 6E 67"));
    assert(configuration.quickSendItems().at(0).isHex);
    assert(configuration.autoReplyRules().size() == 1);
    assert(configuration.autoReplyRules().at(0).enabled);
    assert(configuration.autoReplyRules().at(0).matchText == QStringLiteral("OK"));
    assert(configuration.autoReplyRules().at(0).replyText == QStringLiteral("next"));
    assert(configuration.autoReplyRules().at(0).delayMs == 100);

    QFile::remove(configPath());
    return 0;
}
