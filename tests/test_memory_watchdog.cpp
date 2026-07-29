#include "core/MemoryWatchdog.h"

#include <QCoreApplication>

#include <cassert>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    MemoryWatchdog watchdog;
    quint64 lastBytes = 0;
    int usageSignals = 0;
    int limitSignals = 0;

    QObject::connect(&watchdog, &MemoryWatchdog::memoryUsageChanged, &app, [&](quint64 bytes)
    {
        lastBytes = bytes;
        ++usageSignals;
    });
    QObject::connect(&watchdog, &MemoryWatchdog::memoryLimitExceeded, &app, [&](quint64 bytes)
    {
        lastBytes = bytes;
        ++limitSignals;
    });

    assert(watchdog.intervalMs() == 30000);
    assert(!watchdog.isRunning());

    watchdog.start();
    assert(watchdog.isRunning());
    assert(usageSignals == 1);
    assert(lastBytes == watchdog.privateBytes());

    watchdog.setLimitBytes(0);
    watchdog.checkNow();
    assert(usageSignals == 2);
    assert(limitSignals == 1);

    return 0;
}
