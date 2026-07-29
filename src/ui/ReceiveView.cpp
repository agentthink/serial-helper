#include "ReceiveView.h"

#include <QCheckBox>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QTextStream>
#include <QVBoxLayout>
#include <QtGlobal>

#include "util/Constants.h"
#include "util/HexUtils.h"

ReceiveView::ReceiveView(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
    setupConnections();
}

void ReceiveView::setupUi()
{
    m_rateTimer.start();
    m_editor = new QPlainTextEdit(this);
    m_editor->setReadOnly(true);
    m_editor->setLineWrapMode(QPlainTextEdit::NoWrap);
    m_editor->document()->setMaximumBlockCount(Constants::MAX_RECEIVE_LINES);

    m_hexModeCheck = new QCheckBox(tr("HEX 显示"), this);
    m_timestampCheck = new QCheckBox(tr("时间戳"), this);
    m_timestampCheck->setChecked(true);
    m_summaryModeCheck = new QCheckBox(tr("摘要模式"), this);
    m_filterEdit = new QLineEdit(this);
    m_filterEdit->setPlaceholderText(tr("过滤 / 高亮关键字"));
    m_filterEdit->setClearButtonEnabled(true);
    m_filterCheck = new QCheckBox(tr("只看匹配"), this);
    m_ignoreCheck = new QCheckBox(tr("忽略匹配"), this);

    m_clearButton = new QPushButton(tr("清空"), this);
    m_clearButton->setToolTip(tr("清空接收区内容"));
    m_saveButton = new QPushButton(tr("保存"), this);
    m_saveButton->setToolTip(tr("保存接收区内容到文件"));

    auto *toolbar = new QHBoxLayout();
    toolbar->addWidget(m_hexModeCheck);
    toolbar->addWidget(m_timestampCheck);
    toolbar->addWidget(m_summaryModeCheck);
    toolbar->addWidget(m_filterEdit, 1);
    toolbar->addWidget(m_filterCheck);
    toolbar->addWidget(m_ignoreCheck);
    toolbar->addStretch();
    toolbar->addWidget(m_clearButton);
    toolbar->addWidget(m_saveButton);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addLayout(toolbar);
    layout->addWidget(m_editor);
}

void ReceiveView::setupConnections()
{
    connect(m_hexModeCheck, &QCheckBox::toggled, this, [this](bool enabled)
    {
        m_isHexMode = enabled;
        renderLogEntries();
        emit hexModeChanged(enabled);
    });
    connect(m_timestampCheck, &QCheckBox::toggled, this, [this](bool enabled)
    {
        m_showTimestamp = enabled;
        renderLogEntries();
        emit timestampVisibleChanged(enabled);
    });
    connect(m_summaryModeCheck, &QCheckBox::toggled, this, [this](bool enabled)
    {
        m_summaryMode = enabled;
        m_allowSummaryAuto = enabled;
    });
    connect(m_filterEdit, &QLineEdit::textChanged, this, [this](const QString &text)
    {
        m_filterKeyword = text;
        renderLogEntries();
    });
    connect(m_filterCheck, &QCheckBox::toggled, this, [this](bool enabled)
    {
        m_filterEnabled = enabled;
        if (enabled && m_ignoreMatches)
        {
            const QSignalBlocker blocker(m_ignoreCheck);
            m_ignoreCheck->setChecked(false);
            m_ignoreMatches = false;
        }
        renderLogEntries();
    });
    connect(m_ignoreCheck, &QCheckBox::toggled, this, [this](bool enabled)
    {
        m_ignoreMatches = enabled;
        if (enabled && m_filterEnabled)
        {
            const QSignalBlocker blocker(m_filterCheck);
            m_filterCheck->setChecked(false);
            m_filterEnabled = false;
        }
        renderLogEntries();
    });
    connect(m_clearButton, &QPushButton::clicked, this, &ReceiveView::clear);
    connect(m_saveButton, &QPushButton::clicked, this, &ReceiveView::saveToFile);
}

void ReceiveView::setHexMode(bool enabled)
{
    m_isHexMode = enabled;
    m_hexModeCheck->setChecked(enabled);
}

void ReceiveView::setTimestampVisible(bool visible)
{
    m_showTimestamp = visible;
    m_timestampCheck->setChecked(visible);
}

void ReceiveView::setFilterKeyword(const QString &keyword)
{
    m_filterKeyword = keyword;
    m_filterEdit->setText(keyword);
}

void ReceiveView::setFilterEnabled(bool enabled)
{
    m_filterEnabled = enabled;
    m_filterCheck->setChecked(enabled);
}

void ReceiveView::setIgnoreMatches(bool enabled)
{
    m_ignoreMatches = enabled;
    m_ignoreCheck->setChecked(enabled);
}

QString ReceiveView::text() const
{
    return m_editor->toPlainText();
}

bool ReceiveView::saveToPath(const QString &path) const
{
    if (path.isEmpty())
    {
        return false;
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
    {
        return false;
    }

    QTextStream stream(&file);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    stream.setCodec("UTF-8");
#endif
    if (path.endsWith(QStringLiteral(".hex"), Qt::CaseInsensitive))
    {
        for (const ReceiveLogEntry &entry : m_logEntries)
        {
            if (!entry.isFrame || !isEntryVisible(entry))
            {
                continue;
            }
            stream << formatPrefix(entry.timestamp, entry.direction)
                   << HexUtils::toHexString(entry.data) << '\n';
        }
        return true;
    }

    stream << m_editor->toPlainText();
    return true;
}

void ReceiveView::appendReceivedFrame(const ReceivedFrame &frame)
{
    if (shouldUseSummaryMode(frame))
    {
        appendSummaryIfDue();
        return;
    }

    appendLogEntry(QStringLiteral("RX"), frame.timestamp, frame.rawData);
    appendLine(formatEntry(m_logEntries.last()));
}

void ReceiveView::appendSentFrame(const SendFrame &frame)
{
    appendLogEntry(QStringLiteral("TX"), frame.timestamp, frame.rawData);
    appendLine(formatEntry(m_logEntries.last()));
}

void ReceiveView::appendSystemLine(const QString &message)
{
    appendTextEntry(message);
    appendLine(formatEntry(m_logEntries.last()));
}

void ReceiveView::clear()
{
    m_editor->clear();
    m_frameTimes.clear();
    m_frameBytes.clear();
    m_recentSummaryLines.clear();
    m_summaryMode = false;
    m_allowSummaryAuto = true;
    const QSignalBlocker blocker(m_summaryModeCheck);
    m_summaryModeCheck->setChecked(false);
    m_summaryFrames = 0;
    m_summaryBytes = 0;
    m_peakBytesPerSecond = 0;
    m_lowRateSinceMs = -1;
    m_logEntries.clear();
}

void ReceiveView::compactMemory()
{
    QString content = m_editor->toPlainText();
    int newlineCount = 0;
    int keepStart = 0;
    for (int i = content.size() - 1; i >= 0; --i)
    {
        if (content.at(i) == QLatin1Char('\n'))
        {
            ++newlineCount;
            if (newlineCount >= Constants::TRIM_RECEIVE_LINES)
            {
                keepStart = i + 1;
                break;
            }
        }
    }

    if (keepStart > 0)
    {
        content = content.mid(keepStart);
    }
    compactLogEntries();

    auto *newEditor = new QPlainTextEdit(this);
    newEditor->setReadOnly(true);
    newEditor->setLineWrapMode(QPlainTextEdit::NoWrap);
    newEditor->document()->setMaximumBlockCount(Constants::MAX_RECEIVE_LINES);
    newEditor->setPlainText(content);

    auto *box = qobject_cast<QVBoxLayout *>(layout());
    if (box != nullptr)
    {
        box->replaceWidget(m_editor, newEditor);
    }

    m_editor->deleteLater();
    m_editor = newEditor;
    applyKeywordHighlight();
    appendSystemLine(tr("接收缓冲区已压缩"));
}

void ReceiveView::saveToFile()
{
    const QString selected = QFileDialog::getSaveFileName(this, tr("保存接收内容"),
                                                          QString(), tr("文本文件 (*.txt);;HEX 文件 (*.hex)"));
    saveToPath(selected);
}

void ReceiveView::toggleHexMode()
{
    setHexMode(!m_isHexMode);
}

void ReceiveView::toggleTimestamp()
{
    setTimestampVisible(!m_showTimestamp);
}

QString ReceiveView::formatPrefix(const QDateTime &timestamp, const QString &direction) const
{
    if (!m_showTimestamp)
    {
        return QStringLiteral("[%1] ").arg(direction);
    }

    return QStringLiteral("[%1] [%2] ")
        .arg(timestamp.toString(QStringLiteral("HH:mm:ss.zzz")), direction);
}

QString ReceiveView::formatFrameEntry(const ReceiveLogEntry &entry) const
{
    const QString content = m_isHexMode
        ? HexUtils::toHexString(entry.data)
        : HexUtils::toAsciiString(entry.data);
    return formatPrefix(entry.timestamp, entry.direction) + content;
}

QString ReceiveView::formatTextEntry(const ReceiveLogEntry &entry) const
{
    return QStringLiteral("----- %1 %2 -----")
        .arg(entry.text, entry.timestamp.toString(QStringLiteral("HH:mm:ss")));
}

QString ReceiveView::formatEntry(const ReceiveLogEntry &entry) const
{
    return entry.isFrame ? formatFrameEntry(entry) : formatTextEntry(entry);
}

bool ReceiveView::isEntryVisible(const ReceiveLogEntry &entry) const
{
    if (m_filterKeyword.trimmed().isEmpty())
    {
        return true;
    }

    const bool matched = formatEntry(entry).contains(m_filterKeyword, Qt::CaseInsensitive);
    if (m_ignoreMatches)
    {
        return !matched;
    }
    if (m_filterEnabled)
    {
        return matched;
    }
    return true;
}

void ReceiveView::appendLine(const QString &line)
{
    if (!m_logEntries.isEmpty() && !isEntryVisible(m_logEntries.last()))
    {
        return;
    }

    m_editor->appendPlainText(line);
    applyKeywordHighlight();
    trimIfNeeded();
}

void ReceiveView::appendLogEntry(const QString &direction, const QDateTime &timestamp, const QByteArray &data)
{
    m_logEntries.append({direction, timestamp, data, QString(), true});
    trimLogEntries();
}

void ReceiveView::appendTextEntry(const QString &text, const QDateTime &timestamp)
{
    m_logEntries.append({QStringLiteral("SYS"), timestamp, QByteArray(), text, false});
    trimLogEntries();
}

void ReceiveView::renderLogEntries()
{
    m_editor->clear();
    for (const ReceiveLogEntry &entry : m_logEntries)
    {
        if (isEntryVisible(entry))
        {
            m_editor->appendPlainText(formatEntry(entry));
        }
    }
    applyKeywordHighlight();
}

void ReceiveView::applyKeywordHighlight()
{
    QList<QTextEdit::ExtraSelection> selections;
    if (m_filterKeyword.trimmed().isEmpty())
    {
        m_editor->setExtraSelections(selections);
        return;
    }

    QTextCharFormat format;
    format.setBackground(QColor(QStringLiteral("#f9e2af")));
    format.setForeground(QColor(QStringLiteral("#11111b")));

    QTextDocument *document = m_editor->document();
    QTextCursor cursor(document);
    while (!(cursor = document->find(m_filterKeyword, cursor)).isNull())
    {
        QTextEdit::ExtraSelection selection;
        selection.cursor = cursor;
        selection.format = format;
        selections.append(selection);
    }

    m_editor->setExtraSelections(selections);
}

bool ReceiveView::shouldUseSummaryMode(const ReceivedFrame &frame)
{
    const qint64 now = m_rateTimer.elapsed();
    updateSummaryStats(frame, now);

    const int framesPerSecond = m_frameTimes.size();
    if (framesPerSecond > 2000)
    {
        const QSignalBlocker blocker(m_summaryModeCheck);
        m_summaryModeCheck->setChecked(true);
        m_lowRateSinceMs = -1;
        m_summaryMode = true;
        return true;
    }

    if (framesPerSecond > 1000 && m_allowSummaryAuto)
    {
        const QSignalBlocker blocker(m_summaryModeCheck);
        m_summaryModeCheck->setChecked(true);
        m_summaryMode = true;
        m_lowRateSinceMs = -1;
    }
    else if (m_summaryMode && framesPerSecond < 500)
    {
        if (m_lowRateSinceMs < 0)
        {
            m_lowRateSinceMs = now;
        }
        else if (now - m_lowRateSinceMs > 3000)
        {
            const QSignalBlocker blocker(m_summaryModeCheck);
            m_summaryModeCheck->setChecked(false);
            m_summaryMode = false;
            m_allowSummaryAuto = true;
            appendSystemLine(tr("摘要模式已结束"));
        }
    }
    else
    {
        m_lowRateSinceMs = -1;
    }

    return m_summaryMode;
}

void ReceiveView::updateSummaryStats(const ReceivedFrame &frame, qint64 now)
{
    m_frameTimes.enqueue(now);
    m_frameBytes.enqueue(frame.rawData.size());
    while (!m_frameTimes.isEmpty() && now - m_frameTimes.head() > 1000)
    {
        m_frameTimes.dequeue();
        m_frameBytes.dequeue();
    }

    m_summaryFrames++;
    m_summaryBytes += quint64(frame.rawData.size());

    quint64 recentBytes = 0;
    for (int bytes : m_frameBytes)
    {
        recentBytes += quint64(bytes);
    }
    m_peakBytesPerSecond = qMax(m_peakBytesPerSecond, recentBytes);

    m_recentSummaryLines.append(summaryPreview(frame.rawData));
    while (m_recentSummaryLines.size() > 5)
    {
        m_recentSummaryLines.removeFirst();
    }
}

QString ReceiveView::summaryPreview(const QByteArray &data) const
{
    if (m_isHexMode)
    {
        return HexUtils::toHexString(data.left(40));
    }
    return HexUtils::toAsciiString(data.left(80));
}

void ReceiveView::appendSummaryIfDue()
{
    const qint64 now = m_rateTimer.elapsed();
    if (now - m_lastSummaryMs < 1000)
    {
        return;
    }

    m_lastSummaryMs = now;
    quint64 recentBytes = 0;
    for (int bytes : m_frameBytes)
    {
        recentBytes += quint64(bytes);
    }

    const int recentFrames = m_frameTimes.size();
    const double averageBytes = recentFrames == 0 ? 0.0 : double(recentBytes) / double(recentFrames);
    appendSystemLine(tr("[摘要] 最近帧数=%1 最近字节=%2 平均字节=%3 峰值KB/s=%4 预览=%5")
                     .arg(recentFrames)
                     .arg(recentBytes)
                     .arg(averageBytes, 0, 'f', 1)
                     .arg(double(m_peakBytesPerSecond) / 1024.0, 0, 'f', 1)
                     .arg(m_recentSummaryLines.join(QStringLiteral(" | "))));
}

void ReceiveView::trimIfNeeded()
{
    if (m_editor->blockCount() <= Constants::MAX_RECEIVE_LINES)
    {
        return;
    }

    QTextCursor cursor(m_editor->document());
    cursor.movePosition(QTextCursor::Start);
    for (int i = 0; i < Constants::TRIM_RECEIVE_LINES && !cursor.atEnd(); ++i)
    {
        cursor.select(QTextCursor::LineUnderCursor);
        cursor.removeSelectedText();
        cursor.deleteChar();
    }
}

void ReceiveView::compactLogEntries()
{
    if (m_logEntries.size() <= Constants::TRIM_RECEIVE_LINES)
    {
        return;
    }

    const int removeCount = m_logEntries.size() - Constants::TRIM_RECEIVE_LINES;
    m_logEntries.erase(m_logEntries.begin(), m_logEntries.begin() + removeCount);
}

void ReceiveView::trimLogEntries()
{
    const int limit = Constants::MAX_RECEIVE_LINES;
    if (m_logEntries.size() <= limit)
    {
        return;
    }

    const int removeCount = qMin(Constants::TRIM_RECEIVE_LINES, m_logEntries.size());
    m_logEntries.erase(m_logEntries.begin(), m_logEntries.begin() + removeCount);
}
