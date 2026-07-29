#pragma once

#include <QElapsedTimer>
#include <QStatusBar>

class QLabel;

class StatusBar : public QStatusBar
{
    Q_OBJECT

public:
    explicit StatusBar(QWidget *parent = nullptr);

    void setPortStatus(const QString &text, bool connected);
    void setCounters(quint64 receivedBytes, quint64 sentBytes);
    void setLogStatus(const QString &text);
    void showError(const QString &message);
    QString portStatusText() const;
    QString counterText() const;
    QString logStatusText() const;

private:
    QLabel *m_portLabel = nullptr;
    QLabel *m_counterLabel = nullptr;
    QLabel *m_logLabel = nullptr;
    QElapsedTimer m_rateTimer;
    quint64 m_lastReceivedBytes = 0;
    quint64 m_lastSentBytes = 0;
};
