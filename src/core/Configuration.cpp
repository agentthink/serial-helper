#include "Configuration.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QSaveFile>

#include "util/Constants.h"

namespace
{
QString parityToString(QSerialPort::Parity parity)
{
    switch (parity)
    {
    case QSerialPort::EvenParity:
        return QStringLiteral("even");
    case QSerialPort::OddParity:
        return QStringLiteral("odd");
    case QSerialPort::MarkParity:
        return QStringLiteral("mark");
    case QSerialPort::SpaceParity:
        return QStringLiteral("space");
    default:
        return QStringLiteral("none");
    }
}

QSerialPort::Parity stringToParity(const QString &value)
{
    if (value == QStringLiteral("even"))
    {
        return QSerialPort::EvenParity;
    }
    if (value == QStringLiteral("odd"))
    {
        return QSerialPort::OddParity;
    }
    if (value == QStringLiteral("mark"))
    {
        return QSerialPort::MarkParity;
    }
    if (value == QStringLiteral("space"))
    {
        return QSerialPort::SpaceParity;
    }
    return QSerialPort::NoParity;
}
}

Configuration &Configuration::instance()
{
    static Configuration configuration;
    return configuration;
}

Configuration::Configuration(QObject *parent)
    : QObject(parent)
{
    m_filePath = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("ComAssistant.json"));
    load();
}

PortSettings Configuration::portSettings() const
{
    return portSettingsFromJson(m_root.value(QStringLiteral("port")).toObject());
}

void Configuration::setPortSettings(const PortSettings &settings)
{
    m_root.insert(QStringLiteral("port"), portSettingsToJson(settings));
    save();
}

bool Configuration::isHexMode() const
{
    return m_root.value(QStringLiteral("hexMode")).toBool(false);
}

void Configuration::setHexMode(bool enabled)
{
    m_root.insert(QStringLiteral("hexMode"), enabled);
    save();
}

bool Configuration::showTimestamp() const
{
    return m_root.value(QStringLiteral("showTimestamp")).toBool(true);
}

void Configuration::setShowTimestamp(bool enabled)
{
    m_root.insert(QStringLiteral("showTimestamp"), enabled);
    save();
}

QString Configuration::lineEnding() const
{
    return m_root.value(QStringLiteral("lineEnding")).toString(QStringLiteral("none"));
}

void Configuration::setLineEnding(const QString &lineEnding)
{
    m_root.insert(QStringLiteral("lineEnding"), lineEnding);
    save();
}

QString Configuration::themeName() const
{
    return m_root.value(QStringLiteral("theme")).toString(QStringLiteral("dark"));
}

void Configuration::setThemeName(const QString &themeName)
{
    m_root.insert(QStringLiteral("theme"), themeName == QStringLiteral("light")
        ? QStringLiteral("light") : QStringLiteral("dark"));
    save();
}

QRect Configuration::windowGeometry() const
{
    const QJsonObject object = m_root.value(QStringLiteral("window")).toObject();
    return QRect(object.value(QStringLiteral("x")).toInt(80),
                 object.value(QStringLiteral("y")).toInt(80),
                 object.value(QStringLiteral("w")).toInt(1100),
                 object.value(QStringLiteral("h")).toInt(720));
}

void Configuration::setWindowGeometry(const QRect &geometry)
{
    QJsonObject object = m_root.value(QStringLiteral("window")).toObject();
    object.insert(QStringLiteral("x"), geometry.x());
    object.insert(QStringLiteral("y"), geometry.y());
    object.insert(QStringLiteral("w"), geometry.width());
    object.insert(QStringLiteral("h"), geometry.height());
    m_root.insert(QStringLiteral("window"), object);
    save();
}

bool Configuration::isWindowMaximized() const
{
    return m_root.value(QStringLiteral("window")).toObject().value(QStringLiteral("maximized")).toBool(false);
}

void Configuration::setWindowMaximized(bool maximized)
{
    QJsonObject object = m_root.value(QStringLiteral("window")).toObject();
    object.insert(QStringLiteral("maximized"), maximized);
    m_root.insert(QStringLiteral("window"), object);
    save();
}

QList<int> Configuration::splitterSizes() const
{
    QList<int> result;
    const QJsonArray items = m_root.value(QStringLiteral("splitterSizes")).toArray();
    for (const QJsonValue &item : items)
    {
        result.append(item.toInt());
    }
    return result;
}

void Configuration::setSplitterSizes(const QList<int> &sizes)
{
    if (sizes.isEmpty())
    {
        return;
    }

    QJsonArray items;
    for (int size : sizes)
    {
        items.append(size);
    }
    m_root.insert(QStringLiteral("splitterSizes"), items);
    save();
}

QStringList Configuration::sendHistory() const
{
    QStringList result;
    const QJsonArray items = m_root.value(QStringLiteral("sendHistory")).toArray();
    for (const QJsonValue &item : items)
    {
        result.append(item.toString());
    }
    return result;
}

void Configuration::addSendHistory(const QString &text)
{
    if (text.trimmed().isEmpty())
    {
        return;
    }

    QStringList history = sendHistory();
    history.removeAll(text);
    history.prepend(text);
    while (history.size() > Constants::SEND_HISTORY_LIMIT)
    {
        history.removeLast();
    }

    QJsonArray items;
    for (const QString &item : history)
    {
        items.append(item);
    }
    m_root.insert(QStringLiteral("sendHistory"), items);
    save();
}

QList<QuickSendItem> Configuration::quickSendItems() const
{
    QList<QuickSendItem> result;
    const QJsonArray items = m_root.value(QStringLiteral("quickSend")).toArray();
    for (const QJsonValue &value : items)
    {
        const QJsonObject object = value.toObject();
        result.append({object.value(QStringLiteral("name")).toString(),
                       object.value(QStringLiteral("data")).toString(),
                       object.value(QStringLiteral("hex")).toBool(false)});
    }

    if (result.isEmpty())
    {
        result.append({QStringLiteral("问候"), QStringLiteral("Hello"), false});
        result.append({QStringLiteral("CRLF"), QStringLiteral("0D 0A"), true});
        result.append({QStringLiteral("AT"), QStringLiteral("AT"), false});
        result.append({QStringLiteral("AT+RST"), QStringLiteral("AT+RST"), false});
        result.append({QStringLiteral("OK"), QStringLiteral("OK"), false});
        result.append({QStringLiteral("NUL"), QStringLiteral("00"), true});
        result.append({QStringLiteral("FF"), QStringLiteral("FF"), true});
        result.append({QStringLiteral("探测"), QStringLiteral("ping"), false});
        result.append({QStringLiteral("自定义"), QString(), false});
    }

    return result;
}

void Configuration::setQuickSendItems(const QList<QuickSendItem> &items)
{
    QJsonArray array;
    for (const QuickSendItem &item : items)
    {
        QJsonObject object;
        object.insert(QStringLiteral("name"), item.name);
        object.insert(QStringLiteral("data"), item.data);
        object.insert(QStringLiteral("hex"), item.isHex);
        array.append(object);
    }
    m_root.insert(QStringLiteral("quickSend"), array);
    save();
}

QList<AutoReplyRule> Configuration::autoReplyRules() const
{
    QList<AutoReplyRule> result;
    const QJsonArray items = m_root.value(QStringLiteral("autoReply")).toArray();
    for (const QJsonValue &value : items)
    {
        const QJsonObject object = value.toObject();
        result.append({object.value(QStringLiteral("enabled")).toBool(false),
                       object.value(QStringLiteral("match")).toString(),
                       object.value(QStringLiteral("matchHex")).toBool(false),
                       object.value(QStringLiteral("reply")).toString(),
                       object.value(QStringLiteral("replyHex")).toBool(false),
                       object.value(QStringLiteral("delayMs")).toInt(0)});
    }
    return result;
}

void Configuration::setAutoReplyRules(const QList<AutoReplyRule> &rules)
{
    QJsonArray array;
    for (const AutoReplyRule &rule : rules)
    {
        QJsonObject object;
        object.insert(QStringLiteral("enabled"), rule.enabled);
        object.insert(QStringLiteral("match"), rule.matchText);
        object.insert(QStringLiteral("matchHex"), rule.matchIsHex);
        object.insert(QStringLiteral("reply"), rule.replyText);
        object.insert(QStringLiteral("replyHex"), rule.replyIsHex);
        object.insert(QStringLiteral("delayMs"), qBound(0, rule.delayMs, 60000));
        array.append(object);
    }
    m_root.insert(QStringLiteral("autoReply"), array);
    save();
}

void Configuration::load()
{
    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly))
    {
        m_root = QJsonObject();
        return;
    }

    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    if (error.error == QJsonParseError::NoError && document.isObject())
    {
        m_root = document.object();
    }
}

void Configuration::save() const
{
    QSaveFile file(m_filePath);
    if (!file.open(QIODevice::WriteOnly))
    {
        return;
    }

    file.write(QJsonDocument(m_root).toJson(QJsonDocument::Indented));
    file.commit();
}

QJsonObject Configuration::portSettingsToJson(const PortSettings &settings) const
{
    QJsonObject object;
    object.insert(QStringLiteral("portName"), settings.portName);
    object.insert(QStringLiteral("baudRate"), settings.baudRate);
    object.insert(QStringLiteral("dataBits"), int(settings.dataBits));
    object.insert(QStringLiteral("stopBits"), int(settings.stopBits));
    object.insert(QStringLiteral("parity"), parityToString(settings.parity));
    object.insert(QStringLiteral("flowControl"), int(settings.flowControl));
    return object;
}

PortSettings Configuration::portSettingsFromJson(const QJsonObject &object) const
{
    PortSettings settings;
    settings.portName = object.value(QStringLiteral("portName")).toString();
    settings.baudRate = object.value(QStringLiteral("baudRate")).toInt(Constants::DEFAULT_BAUD_RATE);
    settings.dataBits = QSerialPort::DataBits(object.value(QStringLiteral("dataBits")).toInt(QSerialPort::Data8));
    settings.stopBits = QSerialPort::StopBits(object.value(QStringLiteral("stopBits")).toInt(QSerialPort::OneStop));
    settings.parity = stringToParity(object.value(QStringLiteral("parity")).toString(QStringLiteral("none")));
    settings.flowControl = QSerialPort::FlowControl(object.value(QStringLiteral("flowControl")).toInt(QSerialPort::NoFlowControl));
    return settings;
}
