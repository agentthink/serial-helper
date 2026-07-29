#include "MemoryWatchdog.h"

#include <QTimer>

#ifdef Q_OS_WIN
#include <windows.h>
#include <psapi.h>
#endif

MemoryWatchdog::MemoryWatchdog(QObject *parent)
    : QObject(parent)
{
    m_timer = new QTimer(this);
    m_timer->setInterval(30000);
    connect(m_timer, &QTimer::timeout, this, &MemoryWatchdog::checkMemory);
}

void MemoryWatchdog::start()
{
    checkMemory();
    m_timer->start();
}

bool MemoryWatchdog::isRunning() const
{
    return m_timer->isActive();
}

int MemoryWatchdog::intervalMs() const
{
    return m_timer->interval();
}

quint64 MemoryWatchdog::privateBytes() const
{
#ifdef Q_OS_WIN
    PROCESS_MEMORY_COUNTERS_EX counters;
    if (GetProcessMemoryInfo(GetCurrentProcess(),
                             reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&counters),
                             sizeof(counters)))
    {
        return quint64(counters.PrivateUsage);
    }
#endif
    return 0;
}

void MemoryWatchdog::setLimitBytes(quint64 bytes)
{
    m_limitBytes = bytes;
}

void MemoryWatchdog::checkNow()
{
    checkMemory();
}

void MemoryWatchdog::checkMemory()
{
    const quint64 bytes = privateBytes();
    emit memoryUsageChanged(bytes);
    if (bytes >= m_limitBytes)
    {
        emit memoryLimitExceeded(bytes);
    }
}
