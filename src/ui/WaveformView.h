#pragma once

#include <QByteArray>
#include <QPoint>
#include <QStringList>
#include <QVector>
#include <QWidget>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QHBoxLayout;
class QPainter;
class QPushButton;
class QSpinBox;

enum class WaveformDataType
{
    UInt8,
    UInt16,
    UInt32,
    Int8,
    Int16,
    Int32,
    Float32
};

class WaveformView : public QWidget
{
    Q_OBJECT

public:
    explicit WaveformView(QWidget *parent = nullptr);

    void setFormat(WaveformDataType type, bool isLittleEndian, int channelCount);
    void setMaxStoredSamples(int count);
    int channelCount() const;
    int totalChannelCount() const;
    int presetCount() const;
    QVector<double> channelSamples(int lineIndex) const;
    QString channelName(int lineIndex) const;
    QString channelUnit(int lineIndex) const;
    double thresholdValue() const;
    bool exportCsvToPath(const QString &path) const;
    bool saveImageToPath(const QString &path);
    void setChannelMeta(int lineIndex, const QString &name, const QString &unit);
    void setThresholdValue(double value);

public slots:
    void appendBytes(const QByteArray &data);
    void appendPoint(double value, int lineIndex);
    void clear();
    void clearChannel(int lineIndex);

protected:
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private slots:
    void updateSettings();
    void applyPreset(int index);
    void exportCsv();
    void saveImage();

private:
    void setupChannelMeta();
    void setupControls();
    QHBoxLayout *createToolbar(QPushButton *clearButton, QPushButton *csvButton, QPushButton *imageButton);
    void connectControls(QPushButton *clearButton, QPushButton *csvButton, QPushButton *imageButton);
    QRect plotRect() const;
    int bytesPerValue() const;
    double readValue(const QByteArray &data, int offset) const;
    void appendSampleSet(const QVector<double> &values);
    void trimSamples();
    void drawPlotBackground(QPainter &painter, const QRect &area);
    void drawSamples(QPainter &painter, const QRect &area, int first, int last,
                     double minValue, double scale);
    void drawSampleSummary(QPainter &painter, const QRect &area, int first, int last,
                           double minValue, double maxValue);
    void drawThreshold(QPainter &painter, const QRect &area, double minValue, double scale);
    void drawLegend(QPainter &painter, const QRect &area);
    QPair<double, double> visibleRange() const;
    int firstVisibleIndex(int sampleCount) const;

    QComboBox *m_typeCombo = nullptr;
    QComboBox *m_endianCombo = nullptr;
    QComboBox *m_presetCombo = nullptr;
    QSpinBox *m_channelSpin = nullptr;
    QDoubleSpinBox *m_thresholdSpin = nullptr;
    QCheckBox *m_autoScaleCheck = nullptr;
    QByteArray m_buffer;
    QVector<QVector<double>> m_channels;
    QStringList m_channelNames;
    QStringList m_channelUnits;
    WaveformDataType m_dataType = WaveformDataType::UInt8;
    bool m_isLittleEndian = true;
    int m_channelCount = 1;
    int m_maxStoredSamples = 5000;
    int m_visibleSamples = 1000;
    int m_viewOffset = 0;
    bool m_isDragging = false;
    QPoint m_lastMousePos;
};
