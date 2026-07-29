#pragma once

#include <QHash>
#include <QJSValue>
#include <QObject>
#include <QTimer>

#include <memory>

class QThread;
class QJSEngine;
class ScriptRuntime;
class ScriptSerialApi;
class ScriptLoggerApi;
class ScriptTimerApi;
class ScriptPlotApi;
class ScriptConsoleApi;
class ScriptSysApi;

class MacroEngine : public QObject
{
    Q_OBJECT

public:
    explicit MacroEngine(QObject *parent = nullptr);
    ~MacroEngine() override;

    MacroEngine(const MacroEngine &) = delete;
    MacroEngine &operator=(const MacroEngine &) = delete;

    void setSerialOpen(bool isOpen);

public slots:
    void evaluateScript(const QString &script);
    void stop();
    void handleReceivedData(const QByteArray &data);

signals:
    void sendRequested(const QByteArray &data, bool isHex);
    void logMessage(const QString &message);
    void plotPointRequested(double value, int lineIndex);
    void plotClearRequested(int lineIndex);
    void scriptError(const QString &message);
    void scriptFinished();

private:
    std::unique_ptr<QThread> m_scriptThread;
    ScriptRuntime *m_runtime = nullptr;
    bool m_isSerialOpen = false;
};

class ScriptSerialApi : public QObject
{
    Q_OBJECT

public:
    explicit ScriptSerialApi(QJSEngine *engine, QObject *parent = nullptr);

    void setOpen(bool isOpen);
    void dispatchReceive(const QByteArray &data);

public slots:
    void send(const QString &text);
    void sendHex(const QString &hexText);
    bool isOpen() const;
    void onReceive(const QJSValue &callback);

signals:
    void sendRequested(const QByteArray &data, bool isHex);
    void errorOccurred(const QString &message);

private:
    bool m_isOpen = false;
    QJSEngine *m_engine = nullptr;
    QJSValue m_receiveCallback;
};

class ScriptLoggerApi : public QObject
{
    Q_OBJECT

public slots:
    void trace(const QString &tag, const QString &message);
    void debug(const QString &tag, const QString &message);
    void info(const QString &tag, const QString &message);
    void warn(const QString &tag, const QString &message);
    void error(const QString &tag, const QString &message);
    void fatal(const QString &tag, const QString &message);

signals:
    void logMessage(const QString &message);

private:
    void write(const QString &level, const QString &tag, const QString &message);
};

class ScriptTimerApi : public QObject
{
    Q_OBJECT

public:
    explicit ScriptTimerApi(QJSEngine *engine, QObject *parent = nullptr);

public slots:
    int once(int ms, const QJSValue &callback);
    int loop(int ms, const QJSValue &callback);
    void stop(int id);
    bool isActive(int id) const;
    void stopAll();

signals:
    void scriptError(const QString &message);

private:
    int startTimer(int ms, const QJSValue &callback, bool singleShot);

    QHash<int, QTimer *> m_timers;
    QJSEngine *m_engine = nullptr;
    int m_nextId = 1;
};

class ScriptPlotApi : public QObject
{
    Q_OBJECT

public slots:
    void addPoint(double value, int lineIndex = 0);
    void clear(int lineIndex = -1);

signals:
    void plotPointRequested(double value, int lineIndex);
    void plotClearRequested(int lineIndex);
};

class ScriptConsoleApi : public QObject
{
    Q_OBJECT

public slots:
    void log(const QString &message);

signals:
    void logMessage(const QString &message);
};

class ScriptSysApi : public QObject
{
    Q_OBJECT

public:
    explicit ScriptSysApi(QJSEngine *engine, QObject *parent = nullptr);

public slots:
    void taskInit(const QJSValue &callback);
    void wait(int ms);
    QJSValue waitUntil(const QString &id, int timeoutMs = -1);
    void publish(const QString &id, const QJSValue &payload = QJSValue());
    void subscribe(const QString &id, const QJSValue &callback);
    void unsubscribe(const QString &id);
    void stopAll();

signals:
    void scriptError(const QString &message);
    void messagePublished(const QString &id);
    void sysStopped();

private:
    QHash<QString, QList<QJSValue>> m_subscribers;
    QHash<QString, QList<QJSValue>> m_waitPayloads;
    QJSEngine *m_engine = nullptr;
    bool m_stopped = false;
};
