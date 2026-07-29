#include "util/HexUtils.h"

#include <cassert>

int main()
{
    const QByteArray hello("Hello");
    assert(HexUtils::toHexString(hello) == QStringLiteral("48 65 6C 6C 6F"));
    assert(HexUtils::toAsciiString(hello) == QStringLiteral("Hello"));

    QByteArray parsed;
    QString error;
    assert(HexUtils::parseHexString(QStringLiteral("48 65 6c 6C 6F"), &parsed, &error));
    assert(parsed == hello);
    assert(!HexUtils::parseHexString(QStringLiteral("4"), &parsed, &error));
    assert(!HexUtils::parseHexString(QStringLiteral("GG"), &parsed, &error));

    const char bytes[] = {char(0x01), char(0x02), 'A'};
    const QByteArray binary(bytes, int(sizeof(bytes)));
    assert(HexUtils::toAsciiString(binary) == QStringLiteral("..A"));

    return 0;
}
