#include "TestScenarioRunner.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>

#include "util/HexUtils.h"

namespace
{
QByteArray parseData(const QJsonObject &object, const QString &key, bool isHex, QString *errorMessage)
{
    const QString text = object.value(key).toString();
    if (!isHex)
    {
        return HexUtils::asciiToBytes(text);
    }

    QByteArray data;
    QString error;
    if (!HexUtils::parseHexString(text, &data, &error))
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = error;
        }
        return QByteArray();
    }
    return data;
}

TestScenarioStep stepFromJson(const QJsonObject &object, int index, QString *errorMessage)
{
    TestScenarioStep step;
    step.name = object.value(QStringLiteral("name")).toString(QStringLiteral("步骤 %1").arg(index + 1));
    step.sendIsHex = object.value(QStringLiteral("sendHex")).toBool(false);
    step.expectIsHex = object.value(QStringLiteral("expectHex")).toBool(false);
    step.timeoutMs = qBound(50, object.value(QStringLiteral("timeoutMs")).toInt(1000), 60000);
    step.sendData = parseData(object, QStringLiteral("send"), step.sendIsHex, errorMessage);
    step.expectData = parseData(object, QStringLiteral("expect"), step.expectIsHex, errorMessage);
    return step;
}
}

TestScenarioRunner::TestScenarioRunner(QObject *parent)
    : QObject(parent),
      m_timeoutTimer(new QTimer(this))
{
    m_timeoutTimer->setSingleShot(true);
    connect(m_timeoutTimer, &QTimer::timeout, this, [this]()
    {
        failCurrentStep(QStringLiteral("等待超时"));
    });
}

bool TestScenarioRunner::loadFromJson(const QString &jsonText, QString *errorMessage)
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(jsonText.toUtf8(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isArray())
    {
        if (errorMessage != nullptr)
        {
            *errorMessage = parseError.errorString();
        }
        return false;
    }

    QList<TestScenarioStep> loadedSteps;
    const QJsonArray array = document.array();
    for (int i = 0; i < array.size(); ++i)
    {
        const TestScenarioStep step = stepFromJson(array.at(i).toObject(), i, errorMessage);
        if (errorMessage != nullptr && !errorMessage->isEmpty())
        {
            return false;
        }
        loadedSteps.append(step);
    }

    m_steps = loadedSteps;
    return true;
}

QList<TestScenarioStep> TestScenarioRunner::steps() const
{
    return m_steps;
}

QString TestScenarioRunner::reportText() const
{
    return m_reportLines.join(QLatin1Char('\n'));
}

bool TestScenarioRunner::isRunning() const
{
    return m_running;
}

void TestScenarioRunner::start()
{
    if (m_steps.isEmpty())
    {
        appendReport(QStringLiteral("没有可运行的测试步骤"));
        emit finished(false);
        return;
    }

    m_reportLines.clear();
    m_receiveBuffer.clear();
    m_currentIndex = 0;
    m_failed = false;
    m_running = true;
    appendReport(QStringLiteral("开始测试，共 %1 步").arg(m_steps.size()));
    runCurrentStep();
}

void TestScenarioRunner::stop()
{
    m_timeoutTimer->stop();
    m_running = false;
    appendReport(QStringLiteral("测试已停止"));
    emit finished(false);
}

void TestScenarioRunner::handleReceivedData(const QByteArray &data)
{
    if (!m_running || m_currentIndex < 0 || m_currentIndex >= m_steps.size())
    {
        return;
    }

    m_receiveBuffer.append(data);
    if (currentExpectationMatched())
    {
        passCurrentStep();
    }
}

void TestScenarioRunner::runCurrentStep()
{
    if (m_currentIndex >= m_steps.size())
    {
        m_running = false;
        appendReport(m_failed ? QStringLiteral("测试完成：失败") : QStringLiteral("测试完成：通过"));
        emit finished(!m_failed);
        return;
    }

    m_receiveBuffer.clear();
    const TestScenarioStep step = m_steps.at(m_currentIndex);
    appendReport(QStringLiteral("运行：%1").arg(step.name));
    if (!step.sendData.isEmpty())
    {
        emit sendRequested(step.sendData, step.sendIsHex);
    }
    if (step.expectData.isEmpty())
    {
        passCurrentStep();
        return;
    }
    m_timeoutTimer->start(step.timeoutMs);
}

void TestScenarioRunner::passCurrentStep()
{
    m_timeoutTimer->stop();
    appendReport(QStringLiteral("通过：%1").arg(m_steps.at(m_currentIndex).name));
    ++m_currentIndex;
    runCurrentStep();
}

void TestScenarioRunner::failCurrentStep(const QString &reason)
{
    m_timeoutTimer->stop();
    appendReport(QStringLiteral("失败：%1（%2）").arg(m_steps.at(m_currentIndex).name, reason));
    m_failed = true;
    ++m_currentIndex;
    runCurrentStep();
}

bool TestScenarioRunner::currentExpectationMatched() const
{
    return m_receiveBuffer.contains(m_steps.at(m_currentIndex).expectData);
}

void TestScenarioRunner::appendReport(const QString &line)
{
    m_reportLines.append(line);
    emit logMessage(line);
}

