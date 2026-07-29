#include "ui/ProtocolView.h"

#include <QApplication>
#include <QPlainTextEdit>

#include <gtest/gtest.h>

TEST(ProtocolViewTest, RendersValidRawAndErrorPanes)
{
    ProtocolView view;
    EXPECT_NE(view.findChild<QPlainTextEdit *>(QStringLiteral("m_rawOutput")), nullptr);
    EXPECT_NE(view.findChild<QPlainTextEdit *>(QStringLiteral("m_validOutput")), nullptr);
    EXPECT_NE(view.findChild<QPlainTextEdit *>(QStringLiteral("m_errorOutput")), nullptr);
    view.setFrameDelimiters(QStringLiteral("AA 55"), QStringLiteral("0D 0A"));

    view.appendData(QByteArray::fromHex("AA5501020D0A"));
    EXPECT_TRUE(view.rawText().contains(QStringLiteral("AA 55 01 02 0D 0A")));
    EXPECT_TRUE(view.validText().contains(QStringLiteral("AA 55 01 02 0D 0A")));
    EXPECT_TRUE(view.validText().contains(QStringLiteral("01 02")));
    EXPECT_TRUE(view.errorText().isEmpty());

    view.clear();
    EXPECT_TRUE(view.validText().isEmpty());
    EXPECT_TRUE(view.errorText().isEmpty());
    EXPECT_TRUE(view.rawText().isEmpty());

    view.setFrameDelimiters(QStringLiteral("A5"), QStringLiteral("5A"));
    view.setChecksumType(ChecksumType::Crc16Modbus);

    QByteArray body = QByteArray::fromHex("A501025A");
    const quint16 crc = ProtocolParser::crc16Modbus(body);
    QByteArray packet = body;
    packet.append(char(crc & 0xFF));
    packet.append(char((crc >> 8) & 0xFF));
    packet[1] = char(0xFF);

    view.appendData(packet);
    EXPECT_TRUE(view.rawText().contains(QStringLiteral("A5 FF 02 5A")));
    EXPECT_TRUE(view.validText().isEmpty());
    EXPECT_FALSE(view.errorText().isEmpty());

    view.clear();
    view.applyPreset(1);
    view.appendPresetExample();
    EXPECT_TRUE(view.configStatusText().contains(QStringLiteral("配置有效")));
    EXPECT_TRUE(view.validText().contains(QStringLiteral("01 03 00 00 00 02")));
    EXPECT_TRUE(view.fieldText().contains(QStringLiteral("站号 = 1")));
    EXPECT_TRUE(view.fieldText().contains(QStringLiteral("寄存器数量 = 2")));

    view.clear();
    view.applyPreset(4);
    view.appendPresetExample();
    EXPECT_TRUE(view.validText().contains(QStringLiteral("55 AA 04 01 02 03 04")));
    EXPECT_TRUE(view.fieldText().contains(QStringLiteral("温度")));
    EXPECT_TRUE(view.errorText().isEmpty());

    view.clear();
    view.applyPreset(5);
    view.appendPresetExample();
    EXPECT_TRUE(view.validText().contains(QStringLiteral("31 CE")));
    EXPECT_TRUE(view.fieldText().contains(QStringLiteral("命令 = 31")));
}

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
