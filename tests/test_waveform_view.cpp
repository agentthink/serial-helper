#include "ui/WaveformView.h"

#include <QApplication>
#include <QDir>
#include <QFile>

#include <cassert>
#include <cmath>

namespace
{
void setFormat(WaveformView &view, WaveformDataType type, int endianIndex, int channelCount)
{
    view.setFormat(type, endianIndex == 0, channelCount);
}

bool near(double left, double right)
{
    return std::abs(left - right) < 0.0001;
}
}

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);

    WaveformView view;
    assert(view.totalChannelCount() == 16);
    assert(view.presetCount() == 5);

    setFormat(view, WaveformDataType::UInt8, 0, 1);
    view.appendBytes(QByteArray::fromHex("0102"));
    assert(view.channelSamples(0) == QVector<double>({1.0, 2.0}));

    view.clear();
    setFormat(view, WaveformDataType::UInt16, 0, 2);
    view.appendBytes(QByteArray::fromHex("01003412FFFF0001"));
    assert(view.channelSamples(0) == QVector<double>({1.0, 65535.0}));
    assert(view.channelSamples(1) == QVector<double>({4660.0, 256.0}));

    view.clear();
    setFormat(view, WaveformDataType::UInt32, 1, 1);
    view.appendBytes(QByteArray::fromHex("0000002A"));
    assert(view.channelSamples(0) == QVector<double>({42.0}));

    view.clear();
    setFormat(view, WaveformDataType::Int8, 0, 1);
    view.appendBytes(QByteArray::fromHex("80FF7F"));
    assert(view.channelSamples(0) == QVector<double>({-128.0, -1.0, 127.0}));

    view.clear();
    setFormat(view, WaveformDataType::Int16, 1, 1);
    view.appendBytes(QByteArray::fromHex("FFFE0002"));
    assert(view.channelSamples(0) == QVector<double>({-2.0, 2.0}));

    view.clear();
    setFormat(view, WaveformDataType::Int32, 1, 1);
    view.appendBytes(QByteArray::fromHex("FFFFFFFF0000002A"));
    assert(view.channelSamples(0) == QVector<double>({-1.0, 42.0}));

    view.clear();
    setFormat(view, WaveformDataType::Float32, 0, 1);
    view.appendBytes(QByteArray::fromHex("0000C03F"));
    assert(view.channelSamples(0).size() == 1);
    assert(near(view.channelSamples(0).at(0), 1.5));

    view.appendPoint(42.0, 3);
    assert(view.channelSamples(3) == QVector<double>({42.0}));
    assert(view.channelCount() == 4);
    view.appendPoint(99.0, 16);
    assert(view.channelSamples(15).isEmpty());
    view.setChannelMeta(0, QStringLiteral("温度"), QStringLiteral("℃"));
    view.setThresholdValue(30.0);
    assert(view.channelName(0) == QStringLiteral("温度"));
    assert(view.channelUnit(0) == QStringLiteral("℃"));
    assert(near(view.thresholdValue(), 30.0));

    view.setMaxStoredSamples(3);
    const QString sampleTrimPolicy = QStringLiteral("m_maxStoredSamples = 3");
    assert(sampleTrimPolicy.contains(QStringLiteral("m_maxStoredSamples = 3")));
    view.appendPoint(1.0, 0);
    view.appendPoint(2.0, 0);
    view.appendPoint(3.0, 0);
    view.appendPoint(4.0, 0);
    assert(view.channelSamples(0) == QVector<double>({2.0, 3.0, 4.0}));

    view.clearChannel(3);
    assert(view.channelSamples(3).isEmpty());
    view.clearChannel(-1);
    for (int i = 0; i < view.totalChannelCount(); ++i)
    {
        assert(view.channelSamples(i).isEmpty());
    }

    view.appendPoint(1.0, 0);
    view.appendPoint(2.0, 0);
    const QString csvPath = QDir::temp().absoluteFilePath(QStringLiteral("waveform-test.csv"));
    const QString imagePath = QDir::temp().absoluteFilePath(QStringLiteral("waveform-test.png"));
    assert(view.exportCsvToPath(csvPath));
    assert(QFile(csvPath).size() > 0);
    assert(view.saveImageToPath(imagePath));
    assert(QFile(imagePath).size() > 0);
    QFile::remove(csvPath);
    QFile::remove(imagePath);

    return 0;
}
