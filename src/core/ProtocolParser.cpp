#include "ProtocolParser.h"

#include <QStringList>

namespace
{
QString hexValueString(const QByteArray &data)
{
    QStringList parts;
    parts.reserve(data.size());
    for (unsigned char byte : data)
    {
        parts.append(QStringLiteral("%1").arg(byte, 2, 16, QLatin1Char('0')).toUpper());
    }
    return parts.join(QLatin1Char(' '));
}

QString asciiValueString(const QByteArray &data)
{
    QString value;
    value.reserve(data.size());
    for (unsigned char byte : data)
    {
        value.append(byte >= 32 && byte <= 126 ? QChar(byte) : QLatin1Char('.'));
    }
    return value;
}

quint16 uint16BE(const QByteArray &data)
{
    return (quint16(quint8(data.at(0))) << 8) | quint8(data.at(1));
}

quint16 uint16LE(const QByteArray &data)
{
    return quint8(data.at(0)) | (quint16(quint8(data.at(1))) << 8);
}

QString fieldValueString(const QByteArray &data, ProtocolFieldFormat format)
{
    if (data.isEmpty())
    {
        return QString();
    }

    switch (format)
    {
    case ProtocolFieldFormat::Ascii:
        return asciiValueString(data);
    case ProtocolFieldFormat::UInt8:
        return QString::number(quint8(data.at(0)));
    case ProtocolFieldFormat::UInt16BE:
        if (data.size() < 2)
        {
            return hexValueString(data);
        }
        return QString::number(uint16BE(data));
    case ProtocolFieldFormat::UInt16LE:
        if (data.size() < 2)
        {
            return hexValueString(data);
        }
        return QString::number(uint16LE(data));
    case ProtocolFieldFormat::Int16BE:
        if (data.size() < 2)
        {
            return hexValueString(data);
        }
        return QString::number(qint16(uint16BE(data)));
    case ProtocolFieldFormat::Int16LE:
        if (data.size() < 2)
        {
            return hexValueString(data);
        }
        return QString::number(qint16(uint16LE(data)));
    case ProtocolFieldFormat::Hex:
        return hexValueString(data);
    }
    return hexValueString(data);
}

QByteArray sensorExample()
{
    QByteArray body = QByteArray::fromHex("55AA0401020304");
    body.append(char(ProtocolParser::crc8(body)));
    return body;
}

QByteArray modbusReadHoldingRegistersExample()
{
    QByteArray body = QByteArray::fromHex("010300000002");
    const quint16 crc = ProtocolParser::crc16Modbus(body);
    body.append(char(crc & 0xFF));
    body.append(char((crc >> 8) & 0xFF));
    return body;
}

ProtocolPreset modbusPreset()
{
    ProtocolConfig config;
    config.fixedFrameSize = 8;
    config.checksumType = ChecksumType::Crc16Modbus;
    config.fields = {
        {QStringLiteral("站号"), 0, 1, ProtocolFieldFormat::UInt8, QString()},
        {QStringLiteral("功能码"), 1, 1, ProtocolFieldFormat::UInt8, QString()},
        {QStringLiteral("起始地址"), 2, 2, ProtocolFieldFormat::UInt16BE, QString()},
        {QStringLiteral("寄存器数量"), 4, 2, ProtocolFieldFormat::UInt16BE, QString()},
        {QStringLiteral("CRC16"), 6, 2, ProtocolFieldFormat::Hex, QString()}
    };
    return {QStringLiteral("Modbus RTU 读保持寄存器"),
            QStringLiteral("8 字节请求帧，CRC16 Modbus 校验"),
            config,
            modbusReadHoldingRegistersExample()};
}

ProtocolPreset nmeaPreset()
{
    ProtocolConfig config;
    config.header = QByteArray("$");
    config.tail = QByteArray("\r\n", 2);
    config.fields = {
        {QStringLiteral("Talker"), 1, 2, ProtocolFieldFormat::Ascii, QString()},
        {QStringLiteral("语句类型"), 3, 3, ProtocolFieldFormat::Ascii, QString()},
        {QStringLiteral("UTC 时间"), 7, 6, ProtocolFieldFormat::Ascii, QString()},
        {QStringLiteral("定位状态"), 18, 1, ProtocolFieldFormat::Ascii, QString()}
    };
    return {QStringLiteral("NMEA 0183 RMC"),
            QStringLiteral("GPS RMC 文本帧，按 CRLF 分帧"),
            config,
            QByteArray("$GPRMC,092751,A,5321.6802,N,00630.3372,W,0.06,31.66,280511,,,A*43\r\n")};
}

ProtocolPreset atPreset()
{
    ProtocolConfig config;
    config.tail = QByteArray("\r\n", 2);
    config.fields = {
        {QStringLiteral("行内容"), 0, 6, ProtocolFieldFormat::Ascii, QString()}
    };
    return {QStringLiteral("AT 指令行"),
            QStringLiteral("按 CRLF 拆分 AT 指令或响应行"),
            config,
            QByteArray("AT+GMR\r\nOK\r\n")};
}

ProtocolPreset sensorPreset()
{
    ProtocolConfig config;
    config.header = QByteArray::fromHex("55AA");
    config.lengthOffset = 2;
    config.lengthSize = 1;
    config.checksumType = ChecksumType::Crc8;
    config.fields = {
        {QStringLiteral("帧头"), 0, 2, ProtocolFieldFormat::Hex, QString()},
        {QStringLiteral("载荷长度"), 2, 1, ProtocolFieldFormat::UInt8, QStringLiteral("字节")},
        {QStringLiteral("温度"), 3, 2, ProtocolFieldFormat::Int16BE, QStringLiteral("0.1℃")},
        {QStringLiteral("湿度"), 5, 2, ProtocolFieldFormat::UInt16BE, QStringLiteral("0.1%RH")},
        {QStringLiteral("CRC8"), 7, 1, ProtocolFieldFormat::Hex, QString()}
    };
    return {QStringLiteral("常见传感器帧"),
            QStringLiteral("55 AA + 长度 + 数据 + CRC8 示例"),
            config,
            sensorExample()};
}

ProtocolPreset stm32Preset()
{
    ProtocolConfig config;
    config.fixedFrameSize = 2;
    config.fields = {
        {QStringLiteral("命令"), 0, 1, ProtocolFieldFormat::Hex, QString()},
        {QStringLiteral("反码"), 1, 1, ProtocolFieldFormat::Hex, QString()}
    };
    return {QStringLiteral("STM32 Bootloader 命令"),
            QStringLiteral("AN3155 UART Bootloader 命令字节和反码"),
            config,
            QByteArray::fromHex("31CE")};
}
}

ProtocolParser::ProtocolParser(const ProtocolConfig &config)
    : m_config(config)
{
}

void ProtocolParser::setConfig(const ProtocolConfig &config)
{
    m_config = config;
    clear();
}

ProtocolConfig ProtocolParser::config() const
{
    return m_config;
}

QList<ParsedFrame> ProtocolParser::appendData(const QByteArray &data)
{
    m_buffer.append(data);
    return parseAvailable();
}

void ProtocolParser::clear()
{
    m_buffer.clear();
}

quint8 ProtocolParser::crc8(const QByteArray &data)
{
    quint8 crc = 0x00;
    for (unsigned char byte : data)
    {
        crc ^= byte;
        for (int i = 0; i < 8; ++i)
        {
            crc = (crc & 0x80) != 0 ? quint8((crc << 1) ^ 0x07) : quint8(crc << 1);
        }
    }
    return crc;
}

quint16 ProtocolParser::crc16Modbus(const QByteArray &data)
{
    quint16 crc = 0xFFFF;
    for (unsigned char byte : data)
    {
        crc ^= byte;
        for (int i = 0; i < 8; ++i)
        {
            crc = (crc & 0x0001) != 0 ? quint16((crc >> 1) ^ 0xA001) : quint16(crc >> 1);
        }
    }
    return crc;
}

quint32 ProtocolParser::crc32(const QByteArray &data)
{
    quint32 crc = 0xFFFFFFFF;
    for (unsigned char byte : data)
    {
        crc ^= byte;
        for (int i = 0; i < 8; ++i)
        {
            crc = (crc & 1U) != 0 ? (crc >> 1) ^ 0xEDB88320U : crc >> 1;
        }
    }
    return ~crc;
}

QList<ParsedFrame> ProtocolParser::parseAvailable()
{
    QList<ParsedFrame> frames;
    if (m_config.header.isEmpty() && m_config.tail.isEmpty() && m_config.lengthSize <= 0
        && m_config.fixedFrameSize <= 0)
    {
        if (!m_buffer.isEmpty())
        {
            frames.append(frameFromRawBuffer());
        }
        return frames;
    }

    while (!m_buffer.isEmpty())
    {
        const int start = m_config.header.isEmpty() ? 0 : m_buffer.indexOf(m_config.header);
        if (start < 0)
        {
            m_buffer.clear();
            break;
        }

        if (start > 0)
        {
            m_buffer.remove(0, start);
        }

        const int end = findFrameEnd(0);
        if (end < 0)
        {
            break;
        }

        const QByteArray frame = m_buffer.left(end);
        m_buffer.remove(0, end);

        if (!verifyChecksum(frame))
        {
            frames.append(parsedFrame(frame, ParsedFrameStatus::InvalidChecksum, QStringLiteral("校验不匹配")));
            continue;
        }

        frames.append(parsedFrame(frame, ParsedFrameStatus::Valid, QStringLiteral("有效帧")));
    }

    return frames;
}

ParsedFrame ProtocolParser::frameFromRawBuffer()
{
    const QByteArray frame = m_buffer;
    m_buffer.clear();
    const ParsedFrameStatus status = verifyChecksum(frame)
        ? ParsedFrameStatus::Valid
        : ParsedFrameStatus::InvalidChecksum;
    const QString message = status == ParsedFrameStatus::Valid
        ? QStringLiteral("原始数据")
        : QStringLiteral("校验不匹配");
    return parsedFrame(frame, status, message);
}

ParsedFrame ProtocolParser::parsedFrame(const QByteArray &frame, ParsedFrameStatus status,
                                        const QString &message) const
{
    return {frame, payloadFromFrame(frame), fieldsFromFrame(frame), status, message};
}

int ProtocolParser::findFrameEnd(int start) const
{
    const int checksumBytes = checksumSize();
    if (m_config.fixedFrameSize > 0)
    {
        return m_buffer.size() >= start + m_config.fixedFrameSize ? start + m_config.fixedFrameSize : -1;
    }

    if (m_config.lengthOffset >= 0 && m_config.lengthSize > 0)
    {
        const int fieldEnd = start + m_config.lengthOffset + m_config.lengthSize;
        if (m_buffer.size() < fieldEnd)
        {
            return -1;
        }

        quint32 length = 0;
        for (int i = 0; i < m_config.lengthSize; ++i)
        {
            length = (length << 8) | quint8(m_buffer.at(start + m_config.lengthOffset + i));
        }

        const int frameSize = m_config.lengthIncludesHeader
            ? int(length)
            : m_config.lengthOffset + m_config.lengthSize + int(length) + m_config.tail.size() + checksumBytes;
        return m_buffer.size() >= start + frameSize ? start + frameSize : -1;
    }

    if (!m_config.tail.isEmpty())
    {
        const int tailIndex = m_buffer.indexOf(m_config.tail, start + m_config.header.size());
        if (tailIndex < 0)
        {
            return -1;
        }
        return tailIndex + m_config.tail.size() + checksumBytes;
    }

    return -1;
}

int ProtocolParser::checksumSize() const
{
    switch (m_config.checksumType)
    {
    case ChecksumType::Crc8:
        return 1;
    case ChecksumType::Crc16Modbus:
        return 2;
    case ChecksumType::Crc32:
        return 4;
    case ChecksumType::None:
        return 0;
    }
    return 0;
}

bool ProtocolParser::verifyChecksum(const QByteArray &frame) const
{
    const int size = checksumSize();
    if (size == 0)
    {
        return true;
    }
    if (frame.size() <= size)
    {
        return false;
    }

    const QByteArray body = frame.left(frame.size() - size);
    const QByteArray actual = frame.right(size);
    if (m_config.checksumType == ChecksumType::Crc8)
    {
        return quint8(actual.at(0)) == crc8(body);
    }
    if (m_config.checksumType == ChecksumType::Crc16Modbus)
    {
        const quint16 expected = quint8(actual.at(0)) | (quint16(quint8(actual.at(1))) << 8);
        return expected == crc16Modbus(body);
    }
    if (m_config.checksumType == ChecksumType::Crc32)
    {
        const quint32 expected = quint32(quint8(actual.at(0)))
            | (quint32(quint8(actual.at(1))) << 8)
            | (quint32(quint8(actual.at(2))) << 16)
            | (quint32(quint8(actual.at(3))) << 24);
        return expected == crc32(body);
    }
    return true;
}

QByteArray ProtocolParser::payloadFromFrame(const QByteArray &frame) const
{
    int begin = m_config.header.size();
    int end = frame.size() - checksumSize() - m_config.tail.size();
    if (m_config.lengthOffset >= 0 && m_config.lengthSize > 0)
    {
        begin = qMax(begin, m_config.lengthOffset + m_config.lengthSize);
    }
    if (end < begin)
    {
        return QByteArray();
    }
    return frame.mid(begin, end - begin);
}

QList<ParsedField> ProtocolParser::fieldsFromFrame(const QByteArray &frame) const
{
    QList<ParsedField> fields;
    for (const ProtocolFieldDefinition &definition : m_config.fields)
    {
        if (definition.offset < 0 || definition.size <= 0)
        {
            continue;
        }
        if (definition.offset + definition.size > frame.size())
        {
            continue;
        }

        const QByteArray raw = frame.mid(definition.offset, definition.size);
        fields.append({definition.name, definition.offset, raw,
                       fieldValueString(raw, definition.format), definition.unit});
    }
    return fields;
}

QList<ProtocolPreset> ProtocolPresetLibrary::presets()
{
    return {modbusPreset(), nmeaPreset(), atPreset(), sensorPreset(), stm32Preset()};
}

ProtocolPreset ProtocolPresetLibrary::presetAt(int index)
{
    const QList<ProtocolPreset> items = presets();
    if (index < 0 || index >= items.size())
    {
        return ProtocolPreset();
    }
    return items.at(index);
}
