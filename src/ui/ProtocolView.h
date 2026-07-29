#pragma once

#include <QWidget>

#include "core/ProtocolParser.h"

class QComboBox;
class QCheckBox;
class QHBoxLayout;
class QLineEdit;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTabWidget;

class ProtocolView : public QWidget
{
    Q_OBJECT

public:
    explicit ProtocolView(QWidget *parent = nullptr);

    void setFrameDelimiters(const QString &headerHex, const QString &tailHex);
    void setChecksumType(ChecksumType type);
    void applyPreset(int index);
    void appendPresetExample();
    QString configStatusText() const;
    QString validText() const;
    QString errorText() const;
    QString rawText() const;
    QString fieldText() const;

public slots:
    void appendData(const QByteArray &data);
    void clear();

private slots:
    void updateParserConfig();

private:
    void setupUi();
    void setupPresetCombo();
    void setupInputs();
    QHBoxLayout *createConfigLayout(QPushButton *clearButton, QPushButton *sampleButton);
    QTabWidget *createOutputTabs();
    void connectSignals(QPushButton *clearButton, QPushButton *sampleButton);
    ProtocolConfig currentConfig() const;
    ProtocolConfig configFromInputs(QStringList *errors) const;
    void appendFrame(const ParsedFrame &frame);
    QByteArray currentExampleData() const;
    void applyConfigToInputs(const ProtocolConfig &config);

    QComboBox *m_presetCombo = nullptr;
    QLineEdit *m_headerEdit = nullptr;
    QLineEdit *m_tailEdit = nullptr;
    QSpinBox *m_lengthOffsetSpin = nullptr;
    QSpinBox *m_lengthSizeSpin = nullptr;
    QCheckBox *m_lengthIncludesHeaderCheck = nullptr;
    QComboBox *m_checksumCombo = nullptr;
    QLabel *m_configStatusLabel = nullptr;
    QPlainTextEdit *m_validOutput = nullptr;
    QPlainTextEdit *m_errorOutput = nullptr;
    QPlainTextEdit *m_rawOutput = nullptr;
    QPlainTextEdit *m_fieldOutput = nullptr;
    ProtocolParser m_parser;
    QList<ProtocolPreset> m_presets;
};
