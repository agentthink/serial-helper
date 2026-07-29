#include "ProtocolView.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStringList>
#include <QTabWidget>
#include <QVBoxLayout>

#include "util/HexUtils.h"

ProtocolView::ProtocolView(QWidget *parent)
    : QWidget(parent)
{
    m_presets = ProtocolPresetLibrary::presets();
    setupUi();
}

void ProtocolView::setFrameDelimiters(const QString &headerHex, const QString &tailHex)
{
    m_headerEdit->setText(headerHex);
    m_tailEdit->setText(tailHex);
    updateParserConfig();
}

void ProtocolView::setChecksumType(ChecksumType type)
{
    m_checksumCombo->setCurrentIndex(int(type));
    updateParserConfig();
}

void ProtocolView::applyPreset(int index)
{
    if (index == 0)
    {
        updateParserConfig();
        return;
    }
    if (index < 1 || index > m_presets.size())
    {
        return;
    }

    const QSignalBlocker blockPreset(m_presetCombo);
    const QSignalBlocker blockHeader(m_headerEdit);
    const QSignalBlocker blockTail(m_tailEdit);
    const QSignalBlocker blockOffset(m_lengthOffsetSpin);
    const QSignalBlocker blockSize(m_lengthSizeSpin);
    const QSignalBlocker blockIncludes(m_lengthIncludesHeaderCheck);
    const QSignalBlocker blockChecksum(m_checksumCombo);

    m_presetCombo->setCurrentIndex(index);
    applyConfigToInputs(m_presets.at(index - 1).config);
    updateParserConfig();
}

void ProtocolView::appendPresetExample()
{
    const QByteArray data = currentExampleData();
    if (!data.isEmpty())
    {
        appendData(data);
    }
}

QString ProtocolView::validText() const
{
    return m_validOutput->toPlainText();
}

QString ProtocolView::errorText() const
{
    return m_errorOutput->toPlainText();
}

QString ProtocolView::rawText() const
{
    return m_rawOutput->toPlainText();
}

QString ProtocolView::fieldText() const
{
    return m_fieldOutput->toPlainText();
}

QString ProtocolView::configStatusText() const
{
    return m_configStatusLabel->text();
}

void ProtocolView::setupUi()
{
    setupPresetCombo();
    setupInputs();

    auto *sampleButton = new QPushButton(tr("填入示例数据"), this);
    sampleButton->setToolTip(tr("将当前协议预设的示例帧追加到解析输入"));
    auto *clearButton = new QPushButton(tr("清空"), this);
    clearButton->setToolTip(tr("清空协议解析结果"));

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addLayout(createConfigLayout(clearButton, sampleButton));
    layout->addWidget(createOutputTabs(), 1);

    connectSignals(clearButton, sampleButton);
    updateParserConfig();
}

void ProtocolView::setupPresetCombo()
{
    m_presetCombo = new QComboBox(this);
    m_presetCombo->addItem(tr("自定义"));
    for (const ProtocolPreset &preset : m_presets)
    {
        m_presetCombo->addItem(preset.name);
    }
}

void ProtocolView::setupInputs()
{
    m_headerEdit = new QLineEdit(this);
    m_headerEdit->setPlaceholderText(QStringLiteral("AA 55"));
    m_tailEdit = new QLineEdit(this);
    m_tailEdit->setPlaceholderText(QStringLiteral("0D 0A"));
    m_lengthOffsetSpin = new QSpinBox(this);
    m_lengthOffsetSpin->setRange(-1, 255);
    m_lengthOffsetSpin->setValue(-1);
    m_lengthSizeSpin = new QSpinBox(this);
    m_lengthSizeSpin->setRange(0, 4);
    m_lengthIncludesHeaderCheck = new QCheckBox(tr("长度包含完整帧"), this);
    m_checksumCombo = new QComboBox(this);
    m_checksumCombo->addItems({tr("无校验"), QStringLiteral("CRC8"),
                               QStringLiteral("CRC16 Modbus"), QStringLiteral("CRC32")});
    m_configStatusLabel = new QLabel(this);
    m_configStatusLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
}

QHBoxLayout *ProtocolView::createConfigLayout(QPushButton *clearButton, QPushButton *sampleButton)
{
    auto *form = new QFormLayout();
    form->addRow(tr("协议预设"), m_presetCombo);
    form->addRow(tr("帧头 HEX"), m_headerEdit);
    form->addRow(tr("帧尾 HEX"), m_tailEdit);
    form->addRow(tr("长度偏移"), m_lengthOffsetSpin);
    form->addRow(tr("长度字节数"), m_lengthSizeSpin);
    form->addRow(QString(), m_lengthIncludesHeaderCheck);
    form->addRow(tr("校验"), m_checksumCombo);
    form->addRow(tr("配置状态"), m_configStatusLabel);

    auto *topLayout = new QHBoxLayout();
    topLayout->addLayout(form, 1);
    topLayout->addWidget(sampleButton);
    topLayout->addWidget(clearButton);
    return topLayout;
}

QTabWidget *ProtocolView::createOutputTabs()
{
    m_validOutput = new QPlainTextEdit(this);
    m_errorOutput = new QPlainTextEdit(this);
    m_rawOutput = new QPlainTextEdit(this);
    m_fieldOutput = new QPlainTextEdit(this);
    m_validOutput->setObjectName(QStringLiteral("m_validOutput"));
    m_errorOutput->setObjectName(QStringLiteral("m_errorOutput"));
    m_rawOutput->setObjectName(QStringLiteral("m_rawOutput"));
    m_fieldOutput->setObjectName(QStringLiteral("m_fieldOutput"));
    for (QPlainTextEdit *output : {m_validOutput, m_errorOutput, m_rawOutput, m_fieldOutput})
    {
        output->setReadOnly(true);
        output->setLineWrapMode(QPlainTextEdit::NoWrap);
    }
    m_errorOutput->setStyleSheet(QStringLiteral("QPlainTextEdit { color: #f38ba8; }"));

    auto *outputTabs = new QTabWidget(this);
    outputTabs->addTab(m_validOutput, tr("有效帧"));
    outputTabs->addTab(m_fieldOutput, tr("字段表"));
    outputTabs->addTab(m_errorOutput, tr("错误帧"));
    outputTabs->addTab(m_rawOutput, tr("原始数据"));
    return outputTabs;
}

void ProtocolView::connectSignals(QPushButton *clearButton, QPushButton *sampleButton)
{
    connect(m_presetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ProtocolView::applyPreset);
    connect(m_headerEdit, &QLineEdit::textChanged, this, &ProtocolView::updateParserConfig);
    connect(m_tailEdit, &QLineEdit::textChanged, this, &ProtocolView::updateParserConfig);
    connect(m_lengthOffsetSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ProtocolView::updateParserConfig);
    connect(m_lengthSizeSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ProtocolView::updateParserConfig);
    connect(m_lengthIncludesHeaderCheck, &QCheckBox::toggled, this, &ProtocolView::updateParserConfig);
    connect(m_checksumCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ProtocolView::updateParserConfig);
    connect(sampleButton, &QPushButton::clicked, this, &ProtocolView::appendPresetExample);
    connect(clearButton, &QPushButton::clicked, this, &ProtocolView::clear);
}

void ProtocolView::appendData(const QByteArray &data)
{
    m_rawOutput->appendPlainText(HexUtils::toHexString(data));
    const QList<ParsedFrame> frames = m_parser.appendData(data);
    for (const ParsedFrame &frame : frames)
    {
        appendFrame(frame);
    }
}

void ProtocolView::clear()
{
    m_parser.clear();
    m_validOutput->clear();
    m_fieldOutput->clear();
    m_errorOutput->clear();
    m_rawOutput->clear();
}

void ProtocolView::updateParserConfig()
{
    QStringList errors;
    m_parser.setConfig(configFromInputs(&errors));
    if (errors.isEmpty())
    {
        m_configStatusLabel->setText(tr("配置有效"));
        m_configStatusLabel->setStyleSheet(QStringLiteral("color: #a6e3a1;"));
        return;
    }

    m_configStatusLabel->setText(errors.join(QStringLiteral("；")));
    m_configStatusLabel->setStyleSheet(QStringLiteral("color: #f38ba8;"));
}

ProtocolConfig ProtocolView::currentConfig() const
{
    return configFromInputs(nullptr);
}

ProtocolConfig ProtocolView::configFromInputs(QStringList *errors) const
{
    ProtocolConfig config;
    QString error;
    if (!HexUtils::parseHexString(m_headerEdit->text(), &config.header, &error) && errors != nullptr)
    {
        errors->append(tr("帧头 HEX 错误：%1").arg(error));
    }
    if (!HexUtils::parseHexString(m_tailEdit->text(), &config.tail, &error) && errors != nullptr)
    {
        errors->append(tr("帧尾 HEX 错误：%1").arg(error));
    }
    config.lengthOffset = m_lengthOffsetSpin->value();
    config.lengthSize = m_lengthSizeSpin->value();
    config.lengthIncludesHeader = m_lengthIncludesHeaderCheck->isChecked();
    config.checksumType = ChecksumType(m_checksumCombo->currentIndex());
    if (m_presetCombo->currentIndex() > 0 && m_presetCombo->currentIndex() <= m_presets.size())
    {
        const ProtocolConfig presetConfig = m_presets.at(m_presetCombo->currentIndex() - 1).config;
        config.fixedFrameSize = presetConfig.fixedFrameSize;
        config.fields = presetConfig.fields;
    }
    return config;
}

void ProtocolView::appendFrame(const ParsedFrame &frame)
{
    const QString line = QStringLiteral("%1 | 载荷=%2")
        .arg(HexUtils::toHexString(frame.rawData), HexUtils::toHexString(frame.payload));
    if (frame.status == ParsedFrameStatus::Valid)
    {
        m_validOutput->appendPlainText(line);
        if (!frame.fields.isEmpty())
        {
            m_fieldOutput->appendPlainText(QStringLiteral("帧: %1").arg(HexUtils::toHexString(frame.rawData)));
            for (const ParsedField &field : frame.fields)
            {
                const QString unitText = field.unit.isEmpty() ? QString() : QStringLiteral(" %1").arg(field.unit);
                m_fieldOutput->appendPlainText(QStringLiteral("  [%1] %2 = %3%4 (原始=%5)")
                                                   .arg(field.offset)
                                                   .arg(field.name, field.value, unitText,
                                                        HexUtils::toHexString(field.rawData)));
            }
        }
        return;
    }

    m_errorOutput->appendPlainText(QStringLiteral("[错误] %1 | %2").arg(frame.message, line));
}

QByteArray ProtocolView::currentExampleData() const
{
    if (m_presetCombo->currentIndex() > 0 && m_presetCombo->currentIndex() <= m_presets.size())
    {
        return m_presets.at(m_presetCombo->currentIndex() - 1).exampleData;
    }

    return QByteArray::fromHex("AA5501020D0A");
}

void ProtocolView::applyConfigToInputs(const ProtocolConfig &config)
{
    m_headerEdit->setText(HexUtils::toHexString(config.header));
    m_tailEdit->setText(HexUtils::toHexString(config.tail));
    m_lengthOffsetSpin->setValue(config.lengthOffset);
    m_lengthSizeSpin->setValue(config.lengthSize);
    m_lengthIncludesHeaderCheck->setChecked(config.lengthIncludesHeader);
    m_checksumCombo->setCurrentIndex(int(config.checksumType));
}
