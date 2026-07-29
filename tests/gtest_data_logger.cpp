#include "core/DataLogger.h"

#include "util/Constants.h"

#include <QCoreApplication>
#include <QDate>
#include <QDir>
#include <QFile>

#include <gtest/gtest.h>

namespace
{
QString logPath()
{
    QDir dir(QCoreApplication::applicationDirPath());
    return dir.filePath(QStringLiteral("logs/ComAssistant_%1.log")
                        .arg(QDate::currentDate().toString(QStringLiteral("yyyyMMdd"))));
}

void removeCurrentLogs()
{
    const QString path = logPath();
    QFile::remove(path);
    for (int i = 0; i < Constants::LOG_ROTATE_COUNT; ++i)
    {
        QFile::remove(QStringLiteral("%1.%2").arg(path).arg(i));
    }
}
}

TEST(DataLoggerTest, WritesRotatesAndHonorsDisabledState)
{
    removeCurrentLogs();

    DataLogger logger(nullptr, 512);

    ReceivedFrame rx;
    rx.rawData = QByteArray("RX", 2);
    rx.timestamp = QDateTime(QDate(2026, 5, 20), QTime(10, 20, 30, 123));

    SendFrame tx;
    tx.rawData = QByteArray("TX", 2);
    tx.timestamp = QDateTime(QDate(2026, 5, 20), QTime(10, 20, 31, 456));

    logger.appendReceivedFrame(rx);
    logger.appendSentFrame(tx);

    QFile file(logPath());
    ASSERT_TRUE(file.open(QIODevice::ReadOnly | QIODevice::Text));
    const QString content = QString::fromUtf8(file.readAll());
    file.close();

    EXPECT_TRUE(content.startsWith(QStringLiteral("# Started: ")));
    EXPECT_TRUE(content.contains(QStringLiteral("2026-05-20 10:20:30.123 RX 52 58")));
    EXPECT_TRUE(content.contains(QStringLiteral("2026-05-20 10:20:31.456 TX 54 58")));
    EXPECT_GT(logger.dailyBytesWritten(), 0);

    for (int i = 0; i < 20 && !QFile::exists(QStringLiteral("%1.0").arg(logPath())); ++i)
    {
        logger.appendReceivedFrame(rx);
    }
    EXPECT_TRUE(QFile::exists(QStringLiteral("%1.0").arg(logPath())));

    logger.appendReceivedFrame(rx);
    EXPECT_TRUE(QFile::exists(logPath()));

    logger.setEnabled(false);
    const qint64 sizeBeforeDisabledWrite = QFile(logPath()).size();
    logger.appendReceivedFrame(rx);
    EXPECT_EQ(QFile(logPath()).size(), sizeBeforeDisabledWrite);

    removeCurrentLogs();
}
