#include "DataLogger.h"

#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QtGlobal>

#include "util/Constants.h"
#include "util/HexUtils.h"

DataLogger::DataLogger(QObject *parent, qint64 rotateBytes)
    : QObject(parent)
    , m_rotateBytes(rotateBytes > 0 ? rotateBytes : Constants::LOG_ROTATE_BYTES)
{
}

DataLogger::~DataLogger()
{
    closeCurrentFile();
}

void DataLogger::setEnabled(bool enabled)
{
    if (m_enabled == enabled)
    {
        return;
    }

    m_enabled = enabled;
    if (!m_enabled)
    {
        closeCurrentFile();
    }
}

bool DataLogger::isEnabled() const
{
    return m_enabled;
}

QString DataLogger::currentFilePath() const
{
    return m_file.fileName();
}

qint64 DataLogger::currentFileSize() const
{
    return m_file.isOpen() ? m_file.size() : 0;
}

qint64 DataLogger::dailyBytesWritten() const
{
    return m_dailyBytesWritten;
}

void DataLogger::appendReceivedFrame(const ReceivedFrame &frame)
{
    appendFrame(QStringLiteral("RX"), frame.rawData, frame.timestamp);
}

void DataLogger::appendSentFrame(const SendFrame &frame)
{
    appendFrame(QStringLiteral("TX"), frame.rawData, frame.timestamp);
}

void DataLogger::resetDailyStateIfNeeded(const QDate &today)
{
    if (m_logDate.isValid() && m_logDate != today)
    {
        closeCurrentFile();
        m_dailyBytesWritten = 0;
        m_dailyLimitReached = false;
    }
}

bool DataLogger::openLogFile(const QDate &today)
{
    QDir dir(QCoreApplication::applicationDirPath());
    if (!dir.exists(QStringLiteral("logs")))
    {
        if (!dir.mkdir(QStringLiteral("logs")))
        {
            emit statusChanged(tr("日志目录无法创建：%1").arg(dir.filePath(QStringLiteral("logs"))));
            return false;
        }
    }

    const QString fileName = QStringLiteral("logs/ComAssistant_%1.log")
        .arg(today.toString(QStringLiteral("yyyyMMdd")));
    m_file.setFileName(dir.filePath(fileName));
    if (!m_file.open(QIODevice::Append | QIODevice::Text))
    {
        emit statusChanged(tr("日志文件无法打开：%1（%2）").arg(m_file.fileName(), m_file.errorString()));
        return false;
    }

    if (!m_logDate.isValid() || m_logDate != today)
    {
        m_dailyBytesWritten = m_file.size();
    }
    m_logDate = today;
    m_stream.setDevice(&m_file);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    m_stream.setCodec("UTF-8");
#endif
    return true;
}

void DataLogger::writeHeaderIfEmpty()
{
    if (m_file.size() == 0)
    {
        const QString header = QStringLiteral("# Started: %1\n")
            .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
        m_stream << header;
        m_stream.flush();
        m_dailyBytesWritten += header.toUtf8().size();
    }
}

bool DataLogger::ensureOpen()
{
    const QDate today = QDate::currentDate();
    resetDailyStateIfNeeded(today);

    if (!m_enabled || m_dailyLimitReached)
    {
        return false;
    }

    if (m_file.isOpen())
    {
        return true;
    }

    if (!openLogFile(today))
    {
        return false;
    }

    writeHeaderIfEmpty();
    return true;
}

bool DataLogger::canWrite(qint64 nextBytes)
{
    if (m_dailyLimitReached)
    {
        return false;
    }

    if (m_dailyBytesWritten + nextBytes <= Constants::DAILY_LOG_LIMIT_BYTES)
    {
        return true;
    }

    m_dailyLimitReached = true;
    if (m_file.isOpen())
    {
        m_file.close();
    }
    emit statusChanged(tr("已达到当日日志上限，日志记录已暂停"));
    return false;
}

void DataLogger::appendFrame(const QString &direction, const QByteArray &data, const QDateTime &timestamp)
{
    if (!ensureOpen())
    {
        return;
    }

    rotateIfNeeded();
    if (!ensureOpen())
    {
        return;
    }

    const QString line = QStringLiteral("%1 %2 %3\n")
        .arg(timestamp.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")),
             direction, HexUtils::toHexString(data));
    const QByteArray encoded = line.toUtf8();
    if (!canWrite(encoded.size()))
    {
        return;
    }

    m_stream << line;
    m_stream.flush();
    m_dailyBytesWritten += encoded.size();
    rotateIfNeeded();
}

void DataLogger::closeCurrentFile()
{
    m_stream.setDevice(nullptr);
    if (m_file.isOpen())
    {
        m_file.close();
    }
}

void DataLogger::rotateIfNeeded()
{
    if (!m_file.isOpen())
    {
        return;
    }

    const QString baseName = m_file.fileName();
    const qint64 fileSize = qMax(m_file.size(), QFileInfo(baseName).size());
    if (fileSize < m_rotateBytes)
    {
        return;
    }

    closeCurrentFile();
    const QString oldest = QStringLiteral("%1.%2").arg(baseName).arg(Constants::LOG_ROTATE_COUNT - 1);
    if (QFile::exists(oldest))
    {
        QFile::remove(oldest);
    }

    for (int i = Constants::LOG_ROTATE_COUNT - 2; i >= 0; --i)
    {
        const QString from = QStringLiteral("%1.%2").arg(baseName).arg(i);
        const QString to = QStringLiteral("%1.%2").arg(baseName).arg(i + 1);
        if (QFile::exists(from))
        {
            QFile::rename(from, to);
        }
    }
    QFile::rename(baseName, QStringLiteral("%1.0").arg(baseName));
    emit statusChanged(tr("日志已轮转"));
}
