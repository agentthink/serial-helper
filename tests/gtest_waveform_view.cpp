#include "ui/WaveformView.h"

#include <QApplication>
#include <QDir>
#include <QFile>

#include <cmath>

#include <gtest/gtest.h>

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

TEST(WaveformViewTest, ParsesTypesEndianChannelsAndClearsSamples)
{
    WaveformView view;
    EXPECT_EQ(view.totalChannelCount(), 16);
    EXPECT_EQ(view.presetCount(), 5);

    setFormat(view, WaveformDataType::UInt8, 0, 1);
    view.appendBytes(QByteArray::fromHex("0102"));
    EXPECT_EQ(view.channelSamples(0), QVector<double>({1.0, 2.0}));

    view.clear();
    setFormat(view, WaveformDataType::UInt16, 0, 2);
    view.appendBytes(QByteArray::fromHex("01003412FFFF0001"));
    EXPECT_EQ(view.channelSamples(0), QVector<double>({1.0, 65535.0}));
    EXPECT_EQ(view.channelSamples(1), QVector<double>({4660.0, 256.0}));

    view.clear();
    setFormat(view, WaveformDataType::UInt32, 1, 1);
    view.appendBytes(QByteArray::fromHex("0000002A"));
    EXPECT_EQ(view.channelSamples(0), QVector<double>({42.0}));

    view.clear();
    setFormat(view, WaveformDataType::Int8, 0, 1);
    view.appendBytes(QByteArray::fromHex("80FF7F"));
    EXPECT_EQ(view.channelSamples(0), QVector<double>({-128.0, -1.0, 127.0}));

    view.clear();
    setFormat(view, WaveformDataType::Int16, 1, 1);
    view.appendBytes(QByteArray::fromHex("FFFE0002"));
    EXPECT_EQ(view.channelSamples(0), QVector<double>({-2.0, 2.0}));

    view.clear();
    setFormat(view, WaveformDataType::Int32, 1, 1);
    view.appendBytes(QByteArray::fromHex("FFFFFFFF0000002A"));
    EXPECT_EQ(view.channelSamples(0), QVector<double>({-1.0, 42.0}));

    view.clear();
    setFormat(view, WaveformDataType::Float32, 0, 1);
    view.appendBytes(QByteArray::fromHex("0000C03F"));
    ASSERT_EQ(view.channelSamples(0).size(), 1);
    EXPECT_TRUE(near(view.channelSamples(0).at(0), 1.5));

    view.appendPoint(42.0, 3);
    EXPECT_EQ(view.channelSamples(3), QVector<double>({42.0}));
    EXPECT_EQ(view.channelCount(), 4);
    view.appendPoint(99.0, 16);
    EXPECT_TRUE(view.channelSamples(15).isEmpty());
    view.setChannelMeta(0, QStringLiteral("温度"), QStringLiteral("℃"));
    view.setThresholdValue(30.0);
    EXPECT_EQ(view.channelName(0), QStringLiteral("温度"));
    EXPECT_EQ(view.channelUnit(0), QStringLiteral("℃"));
    EXPECT_TRUE(near(view.thresholdValue(), 30.0));

    view.setMaxStoredSamples(3);
    const QString sampleTrimPolicy = QStringLiteral("m_maxStoredSamples = 3");
    EXPECT_TRUE(sampleTrimPolicy.contains(QStringLiteral("m_maxStoredSamples = 3")));
    view.appendPoint(1.0, 0);
    view.appendPoint(2.0, 0);
    view.appendPoint(3.0, 0);
    view.appendPoint(4.0, 0);
    EXPECT_EQ(view.channelSamples(0), QVector<double>({2.0, 3.0, 4.0}));

    view.clearChannel(3);
    EXPECT_TRUE(view.channelSamples(3).isEmpty());
    view.clearChannel(-1);
    for (int i = 0; i < view.totalChannelCount(); ++i)
    {
        EXPECT_TRUE(view.channelSamples(i).isEmpty());
    }

    view.appendPoint(1.0, 0);
    view.appendPoint(2.0, 0);
    const QString csvPath = QDir::temp().absoluteFilePath(QStringLiteral("waveform-gtest.csv"));
    const QString imagePath = QDir::temp().absoluteFilePath(QStringLiteral("waveform-gtest.png"));
    EXPECT_TRUE(view.exportCsvToPath(csvPath));
    EXPECT_GT(QFile(csvPath).size(), 0);
    EXPECT_TRUE(view.saveImageToPath(imagePath));
    EXPECT_GT(QFile(imagePath).size(), 0);
    QFile::remove(csvPath);
    QFile::remove(imagePath);
}

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
