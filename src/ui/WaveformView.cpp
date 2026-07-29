#include "WaveformView.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTextStream>
#include <QWheelEvent>

#include <algorithm>
#include <cstring>

namespace
{
QColor channelColor(int index)
{
    static const QVector<QColor> colors = {
        QColor(QStringLiteral("#89b4fa")), QColor(QStringLiteral("#a6e3a1")),
        QColor(QStringLiteral("#f9e2af")), QColor(QStringLiteral("#f38ba8")),
        QColor(QStringLiteral("#cba6f7")), QColor(QStringLiteral("#94e2d5")),
        QColor(QStringLiteral("#fab387")), QColor(QStringLiteral("#f5c2e7")),
        QColor(QStringLiteral("#74c7ec")), QColor(QStringLiteral("#b4befe")),
        QColor(QStringLiteral("#eba0ac")), QColor(QStringLiteral("#89dceb")),
        QColor(QStringLiteral("#a6adc8")), QColor(QStringLiteral("#cdd6f4")),
        QColor(QStringLiteral("#bac2de")), QColor(QStringLiteral("#f2cdcd"))
    };
    return colors.at(index % colors.size());
}
}

WaveformView::WaveformView(QWidget *parent)
    : QWidget(parent),
      m_channels(16)
{
    setMinimumHeight(240);
    setMouseTracking(true);
    setupChannelMeta();
    setupControls();

    auto *clearButton = new QPushButton(tr("清空"), this);
    clearButton->setToolTip(tr("清空波形采样数据"));
    auto *csvButton = new QPushButton(tr("导出CSV"), this);
    csvButton->setToolTip(tr("将当前波形采样导出为 CSV 文件"));
    auto *imageButton = new QPushButton(tr("保存截图"), this);
    imageButton->setToolTip(tr("将当前波形视图保存为 PNG 图片"));

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addLayout(createToolbar(clearButton, csvButton, imageButton));
    layout->addStretch();
    connectControls(clearButton, csvButton, imageButton);
    applyPreset(0);
}

void WaveformView::setupChannelMeta()
{
    for (int i = 0; i < 16; ++i)
    {
        m_channelNames.append(tr("通道%1").arg(i + 1));
        m_channelUnits.append(QString());
    }
}

void WaveformView::setupControls()
{
    m_typeCombo = new QComboBox(this);
    m_typeCombo->addItems({QStringLiteral("UINT8"), QStringLiteral("UINT16"), QStringLiteral("UINT32"),
                           QStringLiteral("INT8"), QStringLiteral("INT16"), QStringLiteral("INT32"),
                           QStringLiteral("FLOAT")});
    m_endianCombo = new QComboBox(this);
    m_endianCombo->addItems({tr("小端"), tr("大端")});
    m_presetCombo = new QComboBox(this);
    m_presetCombo->addItems({tr("预设：UINT8 x1"), tr("预设：UINT16 x2"),
                             tr("预设：INT16 x4 大端"), tr("预设：FLOAT x3"),
                             tr("预设：UINT32 x1")});
    m_channelSpin = new QSpinBox(this);
    m_channelSpin->setRange(1, 16);
    m_channelSpin->setValue(1);
    m_thresholdSpin = new QDoubleSpinBox(this);
    m_thresholdSpin->setRange(-1000000.0, 1000000.0);
    m_thresholdSpin->setDecimals(3);
    m_thresholdSpin->setValue(0.0);
    m_autoScaleCheck = new QCheckBox(tr("Y 轴自适应"), this);
    m_autoScaleCheck->setChecked(true);
}

QHBoxLayout *WaveformView::createToolbar(QPushButton *clearButton, QPushButton *csvButton, QPushButton *imageButton)
{
    auto *toolbar = new QHBoxLayout();
    toolbar->setContentsMargins(8, 6, 8, 0);
    toolbar->addWidget(m_presetCombo);
    toolbar->addWidget(m_typeCombo);
    toolbar->addWidget(m_endianCombo);
    toolbar->addWidget(m_channelSpin);
    toolbar->addWidget(m_thresholdSpin);
    toolbar->addWidget(m_autoScaleCheck);
    toolbar->addWidget(clearButton);
    toolbar->addWidget(csvButton);
    toolbar->addWidget(imageButton);
    toolbar->addStretch();
    return toolbar;
}

void WaveformView::connectControls(QPushButton *clearButton, QPushButton *csvButton, QPushButton *imageButton)
{
    connect(m_typeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &WaveformView::updateSettings);
    connect(m_endianCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &WaveformView::updateSettings);
    connect(m_presetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &WaveformView::applyPreset);
    connect(m_channelSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &WaveformView::updateSettings);
    connect(m_thresholdSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this]()
    {
        update();
    });
    connect(clearButton, &QPushButton::clicked, this, &WaveformView::clear);
    connect(csvButton, &QPushButton::clicked, this, &WaveformView::exportCsv);
    connect(imageButton, &QPushButton::clicked, this, &WaveformView::saveImage);
}

void WaveformView::setFormat(WaveformDataType type, bool isLittleEndian, int channelCount)
{
    m_typeCombo->setCurrentIndex(int(type));
    m_endianCombo->setCurrentIndex(isLittleEndian ? 0 : 1);
    m_channelSpin->setValue(qBound(1, channelCount, 16));
    updateSettings();
}

void WaveformView::setMaxStoredSamples(int count)
{
    m_maxStoredSamples = qMax(1, count);
    trimSamples();
    update();
}

int WaveformView::channelCount() const
{
    return m_channelCount;
}

int WaveformView::totalChannelCount() const
{
    return m_channels.size();
}

int WaveformView::presetCount() const
{
    return m_presetCombo->count();
}

QVector<double> WaveformView::channelSamples(int lineIndex) const
{
    if (lineIndex < 0 || lineIndex >= m_channels.size())
    {
        return {};
    }
    return m_channels.at(lineIndex);
}

QString WaveformView::channelName(int lineIndex) const
{
    return lineIndex >= 0 && lineIndex < m_channelNames.size() ? m_channelNames.at(lineIndex) : QString();
}

QString WaveformView::channelUnit(int lineIndex) const
{
    return lineIndex >= 0 && lineIndex < m_channelUnits.size() ? m_channelUnits.at(lineIndex) : QString();
}

double WaveformView::thresholdValue() const
{
    return m_thresholdSpin->value();
}

bool WaveformView::exportCsvToPath(const QString &path) const
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        return false;
    }

    QTextStream stream(&file);
    stream << "index";
    for (int channel = 0; channel < m_channelCount; ++channel)
    {
        stream << "," << m_channelNames.at(channel);
    }
    stream << "\n";

    const int sampleCount = m_channels.first().size();
    for (int i = 0; i < sampleCount; ++i)
    {
        stream << i;
        for (int channel = 0; channel < m_channelCount; ++channel)
        {
            stream << ",";
            if (i < m_channels.at(channel).size())
            {
                stream << m_channels.at(channel).at(i);
            }
        }
        stream << "\n";
    }
    return true;
}

bool WaveformView::saveImageToPath(const QString &path)
{
    QPixmap pixmap(size());
    render(&pixmap);
    return pixmap.save(path, "PNG");
}

void WaveformView::setChannelMeta(int lineIndex, const QString &name, const QString &unit)
{
    if (lineIndex < 0 || lineIndex >= m_channelNames.size())
    {
        return;
    }
    m_channelNames[lineIndex] = name;
    m_channelUnits[lineIndex] = unit;
    update();
}

void WaveformView::setThresholdValue(double value)
{
    m_thresholdSpin->setValue(value);
    update();
}

void WaveformView::appendBytes(const QByteArray &data)
{
    m_buffer.append(data);
    const int frameSize = bytesPerValue() * m_channelCount;
    if (frameSize <= 0)
    {
        return;
    }

    while (m_buffer.size() >= frameSize)
    {
        QVector<double> values;
        values.reserve(m_channelCount);
        for (int channel = 0; channel < m_channelCount; ++channel)
        {
            values.append(readValue(m_buffer, channel * bytesPerValue()));
        }
        m_buffer.remove(0, frameSize);
        appendSampleSet(values);
    }

    update();
}

void WaveformView::appendPoint(double value, int lineIndex)
{
    if (lineIndex < 0 || lineIndex >= m_channels.size())
    {
        return;
    }

    m_channels[lineIndex].append(value);
    m_channelCount = qMax(m_channelCount, lineIndex + 1);
    m_channelSpin->setValue(m_channelCount);
    trimSamples();
    update();
}

void WaveformView::clear()
{
    m_buffer.clear();
    for (QVector<double> &channel : m_channels)
    {
        channel.clear();
    }
    m_viewOffset = 0;
    update();
}

void WaveformView::clearChannel(int lineIndex)
{
    if (lineIndex < 0)
    {
        clear();
        return;
    }
    if (lineIndex >= m_channels.size())
    {
        return;
    }

    m_channels[lineIndex].clear();
    update();
}

void WaveformView::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_isDragging)
    {
        return;
    }

    const int dx = event->pos().x() - m_lastMousePos.x();
    m_lastMousePos = event->pos();
    const int sampleShift = -dx * m_visibleSamples / qMax(1, plotRect().width());
    m_viewOffset = qMax(0, m_viewOffset + sampleShift);
    update();
}

void WaveformView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && plotRect().contains(event->pos()))
    {
        m_isDragging = true;
        m_lastMousePos = event->pos();
    }
}

void WaveformView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        m_isDragging = false;
    }
}

void WaveformView::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event)

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const QRect area = plotRect();
    drawPlotBackground(painter, area);

    const int sampleCount = m_channels.first().size();
    if (sampleCount < 2)
    {
        painter.setPen(QColor(QStringLiteral("#a6adc8")));
        painter.drawText(area, Qt::AlignCenter, tr("等待数据"));
        return;
    }

    const QPair<double, double> range = visibleRange();
    const double minValue = range.first;
    const double maxValue = range.second;
    const double scale = qFuzzyCompare(minValue, maxValue) ? 1.0 : maxValue - minValue;
    const int first = firstVisibleIndex(sampleCount);
    const int last = qMin(sampleCount, first + m_visibleSamples);

    drawSamples(painter, area, first, last, minValue, scale);
    drawThreshold(painter, area, minValue, scale);
    drawSampleSummary(painter, area, first, last, minValue, maxValue);
    drawLegend(painter, area);
}

void WaveformView::drawPlotBackground(QPainter &painter, const QRect &area)
{
    painter.fillRect(rect(), QColor(QStringLiteral("#181825")));
    painter.fillRect(area, QColor(QStringLiteral("#11111b")));
    painter.setPen(QPen(QColor(QStringLiteral("#45475a")), 1));
    for (int i = 0; i <= 4; ++i)
    {
        const int y = area.top() + area.height() * i / 4;
        painter.drawLine(area.left(), y, area.right(), y);
    }
}

void WaveformView::drawSamples(QPainter &painter, const QRect &area, int first, int last,
                               double minValue, double scale)
{
    for (int channelIndex = 0; channelIndex < m_channelCount; ++channelIndex)
    {
        const QVector<double> &samples = m_channels.at(channelIndex);
        if (samples.size() < 2 || first >= samples.size())
        {
            continue;
        }

        QPainterPath path;
        for (int i = first; i < last && i < samples.size(); ++i)
        {
            const double xRatio = double(i - first) / double(qMax(1, last - first - 1));
            const double yRatio = (samples.at(i) - minValue) / scale;
            const double x = area.left() + xRatio * area.width();
            const double y = area.bottom() - yRatio * area.height();
            if (i == first)
            {
                path.moveTo(x, y);
            }
            else
            {
                path.lineTo(x, y);
            }
        }
        painter.setPen(QPen(channelColor(channelIndex), 1.5));
        painter.drawPath(path);
    }
}

void WaveformView::drawSampleSummary(QPainter &painter, const QRect &area, int first, int last,
                                     double minValue, double maxValue)
{
    painter.setPen(QColor(QStringLiteral("#a6adc8")));
    painter.drawText(area.adjusted(8, 6, -8, -6), Qt::AlignTop | Qt::AlignLeft,
                     tr("采样 %1-%2  Y [%3, %4]")
                     .arg(first).arg(last).arg(minValue, 0, 'g', 4).arg(maxValue, 0, 'g', 4));
}

void WaveformView::drawThreshold(QPainter &painter, const QRect &area, double minValue, double scale)
{
    const double yRatio = (m_thresholdSpin->value() - minValue) / scale;
    const int y = int(area.bottom() - yRatio * area.height());
    if (y < area.top() || y > area.bottom())
    {
        return;
    }
    painter.setPen(QPen(QColor(QStringLiteral("#fab387")), 1, Qt::DashLine));
    painter.drawLine(area.left(), y, area.right(), y);
}

void WaveformView::drawLegend(QPainter &painter, const QRect &area)
{
    int y = area.top() + 24;
    for (int channelIndex = 0; channelIndex < m_channelCount; ++channelIndex)
    {
        const QString unit = m_channelUnits.at(channelIndex).isEmpty()
            ? QString()
            : QStringLiteral(" (%1)").arg(m_channelUnits.at(channelIndex));
        painter.setPen(channelColor(channelIndex));
        painter.drawText(area.left() + 8, y, m_channelNames.at(channelIndex) + unit);
        y += 18;
    }
}

void WaveformView::exportCsv()
{
    const QString path = QFileDialog::getSaveFileName(this, tr("导出波形 CSV"), QString(),
                                                      tr("CSV 文件 (*.csv)"));
    if (!path.isEmpty())
    {
        exportCsvToPath(path);
    }
}

void WaveformView::saveImage()
{
    const QString path = QFileDialog::getSaveFileName(this, tr("保存波形截图"), QString(),
                                                      tr("PNG 图片 (*.png)"));
    if (!path.isEmpty())
    {
        saveImageToPath(path);
    }
}

void WaveformView::wheelEvent(QWheelEvent *event)
{
    const int delta = event->angleDelta().y();
    if (delta > 0)
    {
        m_visibleSamples = qMax(100, m_visibleSamples / 2);
    }
    else if (delta < 0)
    {
        m_visibleSamples = qMin(m_maxStoredSamples, m_visibleSamples * 2);
    }
    update();
}

void WaveformView::updateSettings()
{
    m_dataType = WaveformDataType(m_typeCombo->currentIndex());
    m_isLittleEndian = m_endianCombo->currentIndex() == 0;
    m_channelCount = m_channelSpin->value();
    m_buffer.clear();
    update();
}

void WaveformView::applyPreset(int index)
{
    const QSignalBlocker typeBlocker(m_typeCombo);
    const QSignalBlocker endianBlocker(m_endianCombo);
    const QSignalBlocker channelBlocker(m_channelSpin);
    const QSignalBlocker scaleBlocker(m_autoScaleCheck);

    switch (index)
    {
    case 1:
        m_typeCombo->setCurrentIndex(int(WaveformDataType::UInt16));
        m_endianCombo->setCurrentIndex(0);
        m_channelSpin->setValue(2);
        m_autoScaleCheck->setChecked(true);
        break;
    case 2:
        m_typeCombo->setCurrentIndex(int(WaveformDataType::Int16));
        m_endianCombo->setCurrentIndex(1);
        m_channelSpin->setValue(4);
        m_autoScaleCheck->setChecked(true);
        break;
    case 3:
        m_typeCombo->setCurrentIndex(int(WaveformDataType::Float32));
        m_endianCombo->setCurrentIndex(0);
        m_channelSpin->setValue(3);
        m_autoScaleCheck->setChecked(true);
        break;
    case 4:
        m_typeCombo->setCurrentIndex(int(WaveformDataType::UInt32));
        m_endianCombo->setCurrentIndex(0);
        m_channelSpin->setValue(1);
        m_autoScaleCheck->setChecked(false);
        break;
    default:
        m_typeCombo->setCurrentIndex(int(WaveformDataType::UInt8));
        m_endianCombo->setCurrentIndex(0);
        m_channelSpin->setValue(1);
        m_autoScaleCheck->setChecked(true);
        break;
    }

    updateSettings();
}

QRect WaveformView::plotRect() const
{
    return rect().adjusted(8, 42, -8, -8);
}

int WaveformView::bytesPerValue() const
{
    switch (m_dataType)
    {
    case WaveformDataType::UInt8:
    case WaveformDataType::Int8:
        return 1;
    case WaveformDataType::UInt16:
    case WaveformDataType::Int16:
        return 2;
    case WaveformDataType::UInt32:
    case WaveformDataType::Int32:
    case WaveformDataType::Float32:
        return 4;
    }
    return 1;
}

double WaveformView::readValue(const QByteArray &data, int offset) const
{
    quint32 raw = 0;
    const int size = bytesPerValue();
    for (int i = 0; i < size; ++i)
    {
        const int sourceIndex = m_isLittleEndian ? offset + i : offset + size - i - 1;
        raw |= quint32(quint8(data.at(sourceIndex))) << (8 * i);
    }

    switch (m_dataType)
    {
    case WaveformDataType::UInt8:
        return raw & 0xFFU;
    case WaveformDataType::UInt16:
        return raw & 0xFFFFU;
    case WaveformDataType::UInt32:
        return raw;
    case WaveformDataType::Int8:
        return qint8(raw & 0xFFU);
    case WaveformDataType::Int16:
        return qint16(raw & 0xFFFFU);
    case WaveformDataType::Int32:
        return qint32(raw);
    case WaveformDataType::Float32:
    {
        float value = 0.0f;
        std::memcpy(&value, &raw, sizeof(value));
        return value;
    }
    }
    return 0.0;
}

void WaveformView::appendSampleSet(const QVector<double> &values)
{
    for (int i = 0; i < values.size() && i < m_channels.size(); ++i)
    {
        m_channels[i].append(values.at(i));
    }
    trimSamples();
}

void WaveformView::trimSamples()
{
    for (QVector<double> &channel : m_channels)
    {
        while (channel.size() > m_maxStoredSamples)
        {
            channel.removeFirst();
        }
    }
}

QPair<double, double> WaveformView::visibleRange() const
{
    if (!m_autoScaleCheck->isChecked())
    {
        return qMakePair(0.0, 255.0);
    }

    double minValue = 0.0;
    double maxValue = 1.0;
    bool hasValue = false;
    const int sampleCount = m_channels.first().size();
    const int first = firstVisibleIndex(sampleCount);
    const int last = qMin(sampleCount, first + m_visibleSamples);

    for (int channelIndex = 0; channelIndex < m_channelCount; ++channelIndex)
    {
        const QVector<double> &samples = m_channels.at(channelIndex);
        for (int i = first; i < last && i < samples.size(); ++i)
        {
            const double value = samples.at(i);
            minValue = hasValue ? qMin(minValue, value) : value;
            maxValue = hasValue ? qMax(maxValue, value) : value;
            hasValue = true;
        }
    }

    if (!hasValue || qFuzzyCompare(minValue, maxValue))
    {
        return qMakePair(minValue - 1.0, maxValue + 1.0);
    }
    return qMakePair(minValue, maxValue);
}

int WaveformView::firstVisibleIndex(int sampleCount) const
{
    const int first = sampleCount - m_visibleSamples - m_viewOffset;
    return qBound(0, first, qMax(0, sampleCount - 1));
}
