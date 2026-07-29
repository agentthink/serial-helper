#include "StatusBar.h"

#include <QLabel>
#include <QTimer>

StatusBar::StatusBar(QWidget *parent)
    : QStatusBar(parent)
{
    m_rateTimer.start();
    m_portLabel = new QLabel(tr("未连接"), this);
    m_counterLabel = new QLabel(tr("接收 0 B / 发送 0 B"), this);
    m_logLabel = new QLabel(tr("日志就绪"), this);

    addWidget(m_portLabel);
    addPermanentWidget(m_counterLabel);
    addPermanentWidget(m_logLabel);
}

void StatusBar::setPortStatus(const QString &text, bool connected)
{
    m_portLabel->setText(text);
    m_portLabel->setStyleSheet(connected ? QStringLiteral("color: #a6e3a1;") : QStringLiteral("color: #f38ba8;"));
}

void StatusBar::setCounters(quint64 receivedBytes, quint64 sentBytes)
{
    const qint64 elapsedMs = qMax<qint64>(1, m_rateTimer.restart());
    const quint64 receivedDelta = receivedBytes >= m_lastReceivedBytes ? receivedBytes - m_lastReceivedBytes : 0;
    const quint64 sentDelta = sentBytes >= m_lastSentBytes ? sentBytes - m_lastSentBytes : 0;
    const double rxRate = double(receivedDelta) * 1000.0 / double(elapsedMs) / 1024.0;
    const double txRate = double(sentDelta) * 1000.0 / double(elapsedMs) / 1024.0;
    m_lastReceivedBytes = receivedBytes;
    m_lastSentBytes = sentBytes;
    m_counterLabel->setText(tr("接收 %1 B（%2 KB/s）/ 发送 %3 B（%4 KB/s）")
                            .arg(receivedBytes)
                            .arg(rxRate, 0, 'f', 1)
                            .arg(sentBytes)
                            .arg(txRate, 0, 'f', 1));
}

void StatusBar::setLogStatus(const QString &text)
{
    m_logLabel->setText(text);
}

void StatusBar::showError(const QString &message)
{
    showMessage(message, 5000);
}

QString StatusBar::portStatusText() const
{
    return m_portLabel->text();
}

QString StatusBar::counterText() const
{
    return m_counterLabel->text();
}

QString StatusBar::logStatusText() const
{
    return m_logLabel->text();
}
