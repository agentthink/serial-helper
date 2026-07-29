#include "HexUtils.h"

#include <QChar>
#include <QStringList>

namespace
{
int hexValue(QChar ch)
{
    if (ch >= QLatin1Char('0') && ch <= QLatin1Char('9'))
    {
        return ch.unicode() - QLatin1Char('0').unicode();
    }

    if (ch >= QLatin1Char('a') && ch <= QLatin1Char('f'))
    {
        return ch.unicode() - QLatin1Char('a').unicode() + 10;
    }

    if (ch >= QLatin1Char('A') && ch <= QLatin1Char('F'))
    {
        return ch.unicode() - QLatin1Char('A').unicode() + 10;
    }

    return -1;
}
}

namespace HexUtils
{
QString toHexString(const QByteArray &data)
{
    QStringList parts;
    parts.reserve(data.size());

    for (unsigned char byte : data)
    {
        parts.append(QStringLiteral("%1").arg(byte, 2, 16, QLatin1Char('0')).toUpper());
    }

    return parts.join(QLatin1Char(' '));
}

QString toAsciiString(const QByteArray &data)
{
    QString text;
    text.reserve(data.size());

    for (unsigned char byte : data)
    {
        text.append(byte >= 32 && byte <= 126 ? QChar(byte) : QLatin1Char('.'));
    }

    return text;
}

bool parseHexString(const QString &text, QByteArray *out, QString *errorMessage)
{
    QByteArray result;
    int highNibble = -1;

    for (int i = 0; i < text.size(); ++i)
    {
        const QChar ch = text.at(i);
        if (ch.isSpace() || ch == QLatin1Char(',') || ch == QLatin1Char('-'))
        {
            continue;
        }

        const int value = hexValue(ch);
        if (value < 0)
        {
            if (errorMessage != nullptr)
            {
                *errorMessage = QStringLiteral("HEX 包含非法字符：%1").arg(ch);
            }
            return false;
        }

        if (highNibble < 0)
        {
            highNibble = value;
        }
        else
        {
            result.append(char((highNibble << 4) | value));
            highNibble = -1;
        }
    }

    if (highNibble >= 0)
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = QStringLiteral("HEX 字符数量必须为偶数");
        }
        return false;
    }

    if (out != nullptr)
    {
        *out = result;
    }

    return true;
}

QByteArray asciiToBytes(const QString &text)
{
    return text.toUtf8();
}
}
