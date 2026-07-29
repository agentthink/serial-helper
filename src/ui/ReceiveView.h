#pragma once

#include <QPlainTextEdit>
#include <QElapsedTimer>
#include <QQueue>
#include <QStringList>
#include <QVector>
#include <QWidget>

#include "core/SerialTypes.h"

class QCheckBox;
class QLineEdit;
class QPushButton;

struct ReceiveLogEntry
{
    QString direction;
    QDateTime timestamp;
    QByteArray data;
    QString text;
    bool isFrame = true;
};

class ReceiveView : public QWidget
{
    Q_OBJECT

public:
    explicit ReceiveView(QWidget *parent = nullptr);

    void setHexMode(bool enabled);
    void setTimestampVisible(bool visible);
    void setFilterKeyword(const QString &keyword);
    void setFilterEnabled(bool enabled);
    void setIgnoreMatches(bool enabled);
    QString text() const;
    bool saveToPath(const QString &path) const;

public slots:
    void appendReceivedFrame(const ReceivedFrame &frame);
    void appendSentFrame(const SendFrame &frame);
    void appendSystemLine(const QString &message);
    void clear();
    void compactMemory();
    void saveToFile();
    void toggleHexMode();
    void toggleTimestamp();

signals:
    void hexModeChanged(bool enabled);
    void timestampVisibleChanged(bool visible);

private:
    void setupUi();
    void setupConnections();
    QString formatPrefix(const QDateTime &timestamp, const QString &direction) const;
    QString formatFrameEntry(const ReceiveLogEntry &entry) const;
    QString formatTextEntry(const ReceiveLogEntry &entry) const;
    QString formatEntry(const ReceiveLogEntry &entry) const;
    bool isEntryVisible(const ReceiveLogEntry &entry) const;
    void appendLine(const QString &line);
    void appendLogEntry(const QString &direction, const QDateTime &timestamp, const QByteArray &data);
    void appendTextEntry(const QString &text, const QDateTime &timestamp = QDateTime::currentDateTime());
    void renderLogEntries();
    void applyKeywordHighlight();
    void updateSummaryStats(const ReceivedFrame &frame, qint64 now);
    QString summaryPreview(const QByteArray &data) const;
    bool shouldUseSummaryMode(const ReceivedFrame &frame);
    void appendSummaryIfDue();
    void compactLogEntries();
    void trimIfNeeded();
    void trimLogEntries();

    QPlainTextEdit *m_editor = nullptr;
    QCheckBox *m_hexModeCheck = nullptr;
    QCheckBox *m_timestampCheck = nullptr;
    QCheckBox *m_summaryModeCheck = nullptr;
    QLineEdit *m_filterEdit = nullptr;
    QCheckBox *m_filterCheck = nullptr;
    QCheckBox *m_ignoreCheck = nullptr;
    QPushButton *m_clearButton = nullptr;
    QPushButton *m_saveButton = nullptr;
    bool m_isHexMode = false;
    bool m_showTimestamp = true;
    bool m_summaryMode = false;
    bool m_allowSummaryAuto = true;
    QString m_filterKeyword;
    bool m_filterEnabled = false;
    bool m_ignoreMatches = false;
    QElapsedTimer m_rateTimer;
    QQueue<qint64> m_frameTimes;
    QQueue<int> m_frameBytes;
    QVector<ReceiveLogEntry> m_logEntries;
    QStringList m_recentSummaryLines;
    qint64 m_lastSummaryMs = 0;
    qint64 m_lowRateSinceMs = -1;
    quint64 m_summaryFrames = 0;
    quint64 m_summaryBytes = 0;
    quint64 m_peakBytesPerSecond = 0;
};
