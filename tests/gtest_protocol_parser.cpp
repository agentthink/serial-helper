#include "core/ProtocolParser.h"

#include <gtest/gtest.h>

TEST(ProtocolParserTest, ParsesHeaderTailFrames)
{
    ProtocolConfig tailConfig;
    tailConfig.header = QByteArray::fromHex("AA55");
    tailConfig.tail = QByteArray::fromHex("0D0A");

    ProtocolParser parser(tailConfig);
    const QList<ParsedFrame> frames = parser.appendData(QByteArray::fromHex("00AA5501020D0AAA55030D0A"));

    ASSERT_EQ(frames.size(), 2);
    EXPECT_TRUE(frames.at(0).payload == QByteArray::fromHex("0102"));
    EXPECT_TRUE(frames.at(1).payload == QByteArray::fromHex("03"));
}

TEST(ProtocolParserTest, ValidatesCrc16Modbus)
{
    ProtocolConfig crcConfig;
    crcConfig.header = QByteArray::fromHex("A5");
    crcConfig.tail = QByteArray::fromHex("5A");
    crcConfig.checksumType = ChecksumType::Crc16Modbus;

    QByteArray body = QByteArray::fromHex("A501025A");
    const quint16 crc = ProtocolParser::crc16Modbus(body);
    QByteArray packet = body;
    packet.append(char(crc & 0xFF));
    packet.append(char((crc >> 8) & 0xFF));

    ProtocolParser parser(crcConfig);
    QList<ParsedFrame> frames = parser.appendData(packet);
    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.at(0).status, ParsedFrameStatus::Valid);

    packet[1] = char(0xFF);
    frames = parser.appendData(packet);
    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.at(0).status, ParsedFrameStatus::InvalidChecksum);
}

TEST(ProtocolParserTest, ValidatesCrc8)
{
    ProtocolConfig crcConfig;
    crcConfig.header = QByteArray::fromHex("A5");
    crcConfig.tail = QByteArray::fromHex("5A");
    crcConfig.checksumType = ChecksumType::Crc8;

    QByteArray body = QByteArray::fromHex("A501025A");
    QByteArray packet = body;
    packet.append(char(ProtocolParser::crc8(body)));

    ProtocolParser parser(crcConfig);
    QList<ParsedFrame> frames = parser.appendData(packet);
    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.at(0).status, ParsedFrameStatus::Valid);

    packet[1] = char(0xFF);
    frames = parser.appendData(packet);
    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.at(0).status, ParsedFrameStatus::InvalidChecksum);
}

TEST(ProtocolParserTest, ValidatesCrc32)
{
    ProtocolConfig crcConfig;
    crcConfig.header = QByteArray::fromHex("A5");
    crcConfig.tail = QByteArray::fromHex("5A");
    crcConfig.checksumType = ChecksumType::Crc32;

    QByteArray body = QByteArray::fromHex("A501025A");
    const quint32 crc = ProtocolParser::crc32(body);
    QByteArray packet = body;
    packet.append(char(crc & 0xFF));
    packet.append(char((crc >> 8) & 0xFF));
    packet.append(char((crc >> 16) & 0xFF));
    packet.append(char((crc >> 24) & 0xFF));

    ProtocolParser parser(crcConfig);
    QList<ParsedFrame> frames = parser.appendData(packet);
    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.at(0).status, ParsedFrameStatus::Valid);

    packet[1] = char(0xFF);
    frames = parser.appendData(packet);
    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.at(0).status, ParsedFrameStatus::InvalidChecksum);
}

TEST(ProtocolParserTest, ParsesLengthFieldFrames)
{
    ProtocolConfig lengthConfig;
    lengthConfig.header = QByteArray::fromHex("7E");
    lengthConfig.tail = QByteArray::fromHex("7F");
    lengthConfig.lengthOffset = 1;
    lengthConfig.lengthSize = 1;

    ProtocolParser parser(lengthConfig);
    const QList<ParsedFrame> frames = parser.appendData(QByteArray::fromHex("7E03AABBCC7F7E01DD7F"));

    ASSERT_EQ(frames.size(), 2);
    EXPECT_TRUE(frames.at(0).payload == QByteArray::fromHex("AABBCC"));
    EXPECT_TRUE(frames.at(1).payload == QByteArray::fromHex("DD"));
}

TEST(ProtocolParserTest, ParsesFullFrameLengthMode)
{
    ProtocolConfig fullLengthConfig;
    fullLengthConfig.header = QByteArray::fromHex("7E");
    fullLengthConfig.lengthOffset = 1;
    fullLengthConfig.lengthSize = 1;
    fullLengthConfig.lengthIncludesHeader = true;

    ProtocolParser parser(fullLengthConfig);
    const QList<ParsedFrame> frames = parser.appendData(QByteArray::fromHex("7E04AA557E03CC"));

    ASSERT_EQ(frames.size(), 2);
    EXPECT_TRUE(frames.at(0).rawData == QByteArray::fromHex("7E04AA55"));
    EXPECT_TRUE(frames.at(1).rawData == QByteArray::fromHex("7E03CC"));
}

TEST(ProtocolParserTest, ProvidesBuiltInProtocolPresetsAndFields)
{
    const QList<ProtocolPreset> presets = ProtocolPresetLibrary::presets();
    ASSERT_GE(presets.size(), 5);
    EXPECT_TRUE(presets.at(0).name.contains(QStringLiteral("Modbus")));
    EXPECT_TRUE(presets.at(1).name.contains(QStringLiteral("NMEA")));
    EXPECT_TRUE(presets.at(2).name.contains(QStringLiteral("AT")));
    EXPECT_TRUE(presets.at(3).name.contains(QStringLiteral("传感器")));
    EXPECT_TRUE(presets.at(4).name.contains(QStringLiteral("STM32")));

    ProtocolParser modbusParser(presets.at(0).config);
    QList<ParsedFrame> frames = modbusParser.appendData(presets.at(0).exampleData);
    ASSERT_EQ(frames.size(), 1);
    EXPECT_EQ(frames.at(0).status, ParsedFrameStatus::Valid);
    ASSERT_EQ(frames.at(0).fields.size(), 5);
    EXPECT_EQ(frames.at(0).fields.at(0).name, QStringLiteral("站号"));
    EXPECT_EQ(frames.at(0).fields.at(0).value, QStringLiteral("1"));
    EXPECT_EQ(frames.at(0).fields.at(3).value, QStringLiteral("2"));

    ProtocolParser stm32Parser(presets.at(4).config);
    frames = stm32Parser.appendData(QByteArray::fromHex("31CE00FF"));
    ASSERT_EQ(frames.size(), 2);
    ASSERT_FALSE(frames.at(0).fields.isEmpty());
    EXPECT_EQ(frames.at(0).fields.at(0).name, QStringLiteral("命令"));
    EXPECT_EQ(frames.at(0).fields.at(0).value, QStringLiteral("31"));
}
