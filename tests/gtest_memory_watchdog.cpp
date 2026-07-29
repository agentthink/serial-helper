#include "core/MemoryWatchdog.h"

#include <QCoreApplication>

#include <gtest/gtest.h>

TEST(MemoryWatchdogTest, StartsTimerReportsUsageAndEmitsLimit)
{
    MemoryWatchdog watchdog;
    quint64 lastBytes = 0;
    int usageSignals = 0;
    int limitSignals = 0;

    QObject::connect(&watchdog, &MemoryWatchdog::memoryUsageChanged, qApp, [&](quint64 bytes)
    {
        lastBytes = bytes;
        ++usageSignals;
    });
    QObject::connect(&watchdog, &MemoryWatchdog::memoryLimitExceeded, qApp, [&](quint64 bytes)
    {
        lastBytes = bytes;
        ++limitSignals;
    });

    EXPECT_EQ(watchdog.intervalMs(), 30000);
    EXPECT_FALSE(watchdog.isRunning());

    watchdog.start();
    EXPECT_TRUE(watchdog.isRunning());
    EXPECT_EQ(usageSignals, 1);
    EXPECT_EQ(lastBytes, watchdog.privateBytes());

    watchdog.setLimitBytes(0);
    watchdog.checkNow();
    EXPECT_EQ(usageSignals, 2);
    EXPECT_EQ(limitSignals, 1);
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
