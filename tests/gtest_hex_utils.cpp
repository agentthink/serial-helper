#include "util/HexUtils.h"

#include <gtest/gtest.h>

TEST(HexUtilsTest, FormatsHexAndAscii)
{
    const QByteArray hello("Hello");

    EXPECT_TRUE(HexUtils::toHexString(hello) == QStringLiteral("48 65 6C 6C 6F"));
    EXPECT_TRUE(HexUtils::toAsciiString(hello) == QStringLiteral("Hello"));
}

TEST(HexUtilsTest, ParsesValidHex)
{
    QByteArray parsed;
    QString error;

    EXPECT_TRUE(HexUtils::parseHexString(QStringLiteral("48 65 6c 6C 6F"), &parsed, &error));
    EXPECT_TRUE(parsed == QByteArray("Hello"));
}

TEST(HexUtilsTest, RejectsInvalidHex)
{
    QByteArray parsed;
    QString error;

    EXPECT_FALSE(HexUtils::parseHexString(QStringLiteral("4"), &parsed, &error));
    EXPECT_FALSE(HexUtils::parseHexString(QStringLiteral("GG"), &parsed, &error));
}

TEST(HexUtilsTest, ReplacesNonPrintableAscii)
{
    const char bytes[] = {char(0x01), char(0x02), 'A'};
    const QByteArray binary(bytes, int(sizeof(bytes)));

    EXPECT_TRUE(HexUtils::toAsciiString(binary) == QStringLiteral("..A"));
}
