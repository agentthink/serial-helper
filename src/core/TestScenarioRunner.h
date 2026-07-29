#pragma once

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QString>

struct TestScenarioStep
{
    QString name;
    QByteArray sendData;
    bool sendIsHex = false;
    QByteArray expectData;
    bool expectIsHex = false;
    int timeoutMs = 1000;
};

class QTimer;

class TestScenarioRunner : public QObject
{
    Q_OBJECT

public:
    explicit TestScenarioRunner(QObject *parent = nullptr);

    bool loadFromJson(const QString &jsonText, QString *errorMessage = nullptr);
    QList<TestScenarioStep> steps() const;
    QString reportText() const;
    bool isRunning() const;

public slots:
    void start();
    void stop();
    void handleReceivedData(const QByteArray &data);

signals:
    void sendRequested(const QByteArray &data, bool isHex);
    void logMessage(const QString &message);
    void finished(bool passed);

private:
    void runCurrentStep();
    void passCurrentStep();
    void failCurrentStep(const QString &reason);
    bool currentExpectationMatched() const;
    void appendReport(const QString &line);

    QList<TestScenarioStep> m_steps;
    QStringList m_reportLines;
    QByteArray m_receiveBuffer;
    QTimer *m_timeoutTimer = nullptr;
    int m_currentIndex = -1;
    bool m_running = false;
    bool m_failed = false;
};

