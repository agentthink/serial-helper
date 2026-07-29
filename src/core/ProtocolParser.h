#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

enum class ProtocolFieldFormat
{
    Hex,
    Ascii,
    UInt8,
    UInt16BE,
    UInt16LE,
    Int16BE,
    Int16LE
};

enum class ChecksumType
{
    None,
    Crc8,
    Crc16Modbus,
    Crc32
};

enum class ParsedFrameStatus
{
    Valid,
    InvalidChecksum,
    Incomplete
};

struct ProtocolFieldDefinition
{
    QString name;
    int offset = 0;
    int size = 0;
    ProtocolFieldFormat format = ProtocolFieldFormat::Hex;
    QString unit;
};

struct ParsedField
{
    QString name;
    int offset = 0;
    QByteArray rawData;
    QString value;
    QString unit;
};

struct ProtocolConfig
{
    QByteArray header;
    QByteArray tail;
    int lengthOffset = -1;
    int lengthSize = 0;
    int fixedFrameSize = 0;
    bool lengthIncludesHeader = false;
    ChecksumType checksumType = ChecksumType::None;
    QList<ProtocolFieldDefinition> fields;
};

struct ParsedFrame
{
    QByteArray rawData;
    QByteArray payload;
    QList<ParsedField> fields;
    ParsedFrameStatus status = ParsedFrameStatus::Valid;
    QString message;
};

struct ProtocolPreset
{
    QString name;
    QString description;
    ProtocolConfig config;
    QByteArray exampleData;
};

class ProtocolParser
{
public:
    explicit ProtocolParser(const ProtocolConfig &config = ProtocolConfig());

    void setConfig(const ProtocolConfig &config);
    ProtocolConfig config() const;

    QList<ParsedFrame> appendData(const QByteArray &data);
    void clear();

    static quint8 crc8(const QByteArray &data);
    static quint16 crc16Modbus(const QByteArray &data);
    static quint32 crc32(const QByteArray &data);

private:
    QList<ParsedFrame> parseAvailable();
    ParsedFrame frameFromRawBuffer();
    ParsedFrame parsedFrame(const QByteArray &frame, ParsedFrameStatus status, const QString &message) const;
    int findFrameEnd(int start) const;
    int checksumSize() const;
    bool verifyChecksum(const QByteArray &frame) const;
    QByteArray payloadFromFrame(const QByteArray &frame) const;
    QList<ParsedField> fieldsFromFrame(const QByteArray &frame) const;

    ProtocolConfig m_config;
    QByteArray m_buffer;
};

class ProtocolPresetLibrary
{
public:
    static QList<ProtocolPreset> presets();
    static ProtocolPreset presetAt(int index);
};
