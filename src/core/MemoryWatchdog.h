#pragma once

#include <QObject>

class QTimer;

class MemoryWatchdog : public QObject
{
    Q_OBJECT

public:
    explicit MemoryWatchdog(QObject *parent = nullptr);

    void start();
    bool isRunning() const;
    int intervalMs() const;
    quint64 privateBytes() const;
    void setLimitBytes(quint64 bytes);
    void checkNow();

signals:
    void memoryUsageChanged(quint64 bytes);
    void memoryLimitExceeded(quint64 bytes);

private slots:
    void checkMemory();

private:
    QTimer *m_timer = nullptr;
    quint64 m_limitBytes = 1024ULL * 1024ULL * 1024ULL;
};
