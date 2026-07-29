#pragma once

#include <QByteArray>
#include <QString>

namespace HexUtils
{
QString toHexString(const QByteArray &data);
QString toAsciiString(const QByteArray &data);
bool parseHexString(const QString &text, QByteArray *out, QString *errorMessage = nullptr);
QByteArray asciiToBytes(const QString &text);
}

