#include "core/ProtocolParser.h"

#include <cassert>

int main()
{
    ProtocolConfig tailConfig;
    tailConfig.header = QByteArray::fromHex("AA55");
    tailConfig.tail = QByteArray::fromHex("0D0A");

    ProtocolParser tailParser(tailConfig);
    QList<ParsedFrame> frames = tailParser.appendData(QByteArray::fromHex("00AA5501020D0AAA55030D0A"));
    assert(frames.size() == 2);
    assert(frames.at(0).payload == QByteArray::fromHex("0102"));
    assert(frames.at(1).payload == QByteArray::fromHex("03"));

    ProtocolConfig crcConfig;
    crcConfig.header = QByteArray::fromHex("A5");
    crcConfig.tail = QByteArray::fromHex("5A");
    crcConfig.checksumType = ChecksumType::Crc16Modbus;

    QByteArray body = QByteArray::fromHex("A501025A");
    const quint16 crc = ProtocolParser::crc16Modbus(body);
    QByteArray packet = body;
    packet.append(char(crc & 0xFF));
    packet.append(char((crc >> 8) & 0xFF));

    ProtocolParser crcParser(crcConfig);
    frames = crcParser.appendData(packet);
    assert(frames.size() == 1);
    assert(frames.at(0).status == ParsedFrameStatus::Valid);

    packet[1] = char(0xFF);
    frames = crcParser.appendData(packet);
    assert(frames.size() == 1);
    assert(frames.at(0).status == ParsedFrameStatus::InvalidChecksum);

    ProtocolConfig crc8Config;
    crc8Config.header = QByteArray::fromHex("A5");
    crc8Config.tail = QByteArray::fromHex("5A");
    crc8Config.checksumType = ChecksumType::Crc8;

    body = QByteArray::fromHex("A501025A");
    packet = body;
    packet.append(char(ProtocolParser::crc8(body)));

    ProtocolParser crc8Parser(crc8Config);
    frames = crc8Parser.appendData(packet);
    assert(frames.size() == 1);
    assert(frames.at(0).status == ParsedFrameStatus::Valid);

    packet[1] = char(0xFF);
    frames = crc8Parser.appendData(packet);
    assert(frames.size() == 1);
    assert(frames.at(0).status == ParsedFrameStatus::InvalidChecksum);

    ProtocolConfig crc32Config;
    crc32Config.header = QByteArray::fromHex("A5");
    crc32Config.tail = QByteArray::fromHex("5A");
    crc32Config.checksumType = ChecksumType::Crc32;

    body = QByteArray::fromHex("A501025A");
    const quint32 crc32 = ProtocolParser::crc32(body);
    packet = body;
    packet.append(char(crc32 & 0xFF));
    packet.append(char((crc32 >> 8) & 0xFF));
    packet.append(char((crc32 >> 16) & 0xFF));
    packet.append(char((crc32 >> 24) & 0xFF));

    ProtocolParser crc32Parser(crc32Config);
    frames = crc32Parser.appendData(packet);
    assert(frames.size() == 1);
    assert(frames.at(0).status == ParsedFrameStatus::Valid);

    packet[1] = char(0xFF);
    frames = crc32Parser.appendData(packet);
    assert(frames.size() == 1);
    assert(frames.at(0).status == ParsedFrameStatus::InvalidChecksum);

    ProtocolConfig lengthConfig;
    lengthConfig.header = QByteArray::fromHex("7E");
    lengthConfig.tail = QByteArray::fromHex("7F");
    lengthConfig.lengthOffset = 1;
    lengthConfig.lengthSize = 1;

    ProtocolParser lengthParser(lengthConfig);
    frames = lengthParser.appendData(QByteArray::fromHex("7E03AABBCC7F7E01DD7F"));
    assert(frames.size() == 2);
    assert(frames.at(0).payload == QByteArray::fromHex("AABBCC"));
    assert(frames.at(1).payload == QByteArray::fromHex("DD"));

    ProtocolConfig fullLengthConfig;
    fullLengthConfig.header = QByteArray::fromHex("7E");
    fullLengthConfig.lengthOffset = 1;
    fullLengthConfig.lengthSize = 1;
    fullLengthConfig.lengthIncludesHeader = true;

    ProtocolParser fullLengthParser(fullLengthConfig);
    frames = fullLengthParser.appendData(QByteArray::fromHex("7E04AA557E03CC"));
    assert(frames.size() == 2);
    assert(frames.at(0).rawData == QByteArray::fromHex("7E04AA55"));
    assert(frames.at(1).rawData == QByteArray::fromHex("7E03CC"));

    const QList<ProtocolPreset> presets = ProtocolPresetLibrary::presets();
    assert(presets.size() >= 5);
    assert(presets.at(0).name.contains(QStringLiteral("Modbus")));
    assert(presets.at(1).name.contains(QStringLiteral("NMEA")));
    assert(presets.at(2).name.contains(QStringLiteral("AT")));
    assert(presets.at(3).name.contains(QStringLiteral("传感器")));
    assert(presets.at(4).name.contains(QStringLiteral("STM32")));

    ProtocolParser modbusParser(presets.at(0).config);
    frames = modbusParser.appendData(presets.at(0).exampleData);
    assert(frames.size() == 1);
    assert(frames.at(0).status == ParsedFrameStatus::Valid);
    assert(frames.at(0).fields.size() == 5);
    assert(frames.at(0).fields.at(0).name == QStringLiteral("站号"));
    assert(frames.at(0).fields.at(0).value == QStringLiteral("1"));
    assert(frames.at(0).fields.at(3).value == QStringLiteral("2"));

    ProtocolParser stm32Parser(presets.at(4).config);
    frames = stm32Parser.appendData(QByteArray::fromHex("31CE00FF"));
    assert(frames.size() == 2);
    assert(frames.at(0).fields.at(0).name == QStringLiteral("命令"));
    assert(frames.at(0).fields.at(0).value == QStringLiteral("31"));

    return 0;
}
