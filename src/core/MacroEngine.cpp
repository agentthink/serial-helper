#include "MacroEngine.h"

#include <QDateTime>
#include <QEventLoop>
#include <QJSEngine>
#include <QJSValue>
#include <QPointer>
#include <QThread>
#include <QTimer>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

#include "util/HexUtils.h"

namespace
{
constexpr int SCRIPT_TIMEOUT_SECONDS = 3;

class ScriptTimeoutToken
{
public:
    explicit ScriptTimeoutToken(QJSEngine *engine)
        : m_engine(engine),
          m_thread([this]()
          {
              std::unique_lock<std::mutex> lock(m_mutex);
              const bool cancelled = m_condition.wait_for(lock,
                  std::chrono::seconds(SCRIPT_TIMEOUT_SECONDS), [this]()
                  {
                      return !m_active;
                  });
              if (!cancelled && m_engine != nullptr)
              {
                  lock.unlock();
                  m_engine->setInterrupted(true);
              }
          })
    {
    }

    ~ScriptTimeoutToken()
    {
        cancel();
    }

    ScriptTimeoutToken(const ScriptTimeoutToken &) = delete;
    ScriptTimeoutToken &operator=(const ScriptTimeoutToken &) = delete;

    void cancel()
    {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_active = false;
        }
        m_condition.notify_all();
        if (m_thread.joinable())
        {
            m_thread.join();
        }
    }

private:
    QPointer<QJSEngine> m_engine;
    std::mutex m_mutex;
    std::condition_variable m_condition;
    std::thread m_thread;
    bool m_active = true;
};

std::shared_ptr<ScriptTimeoutToken> armScriptTimeout(QJSEngine *engine)
{
    engine->setInterrupted(false);
    return std::make_shared<ScriptTimeoutToken>(engine);
}

QJSValue callWithTimeout(QJSEngine *engine, QJSValue callback, const QJSValueList &args = {})
{
    std::shared_ptr<ScriptTimeoutToken> token = armScriptTimeout(engine);
    QJSValue result = callback.call(args);
    token->cancel();
    engine->setInterrupted(false);
    return result;
}
}

class ScriptRuntime : public QObject
{
public:
    explicit ScriptRuntime(MacroEngine *facade)
        : m_facade(facade)
    {
    }

    ~ScriptRuntime() override
    {
        clearEngine();
    }

    void resetEngine();
    void clearEngine();
    void evaluateScript(const QString &script);
    void stop();
    void setSerialOpen(bool isOpen);
    void handleReceivedData(const QByteArray &data);

private:
    QPointer<MacroEngine> m_facade;
    std::unique_ptr<QJSEngine> m_engine;
    ScriptSerialApi *m_serialApi = nullptr;
    ScriptLoggerApi *m_loggerApi = nullptr;
    ScriptTimerApi *m_timerApi = nullptr;
    ScriptPlotApi *m_plotApi = nullptr;
    ScriptConsoleApi *m_consoleApi = nullptr;
    ScriptSysApi *m_sysApi = nullptr;
    bool m_isSerialOpen = false;
    std::shared_ptr<ScriptTimeoutToken> m_evaluationToken;
};

MacroEngine::MacroEngine(QObject *parent)
    : QObject(parent)
{
    m_scriptThread = std::make_unique<QThread>();
    m_scriptThread->setObjectName(QStringLiteral("MacroEngineThread"));
    m_runtime = new ScriptRuntime(this);
    m_runtime->moveToThread(m_scriptThread.get());
    m_scriptThread->start();
    QMetaObject::invokeMethod(m_runtime, [this]()
    {
        m_runtime->resetEngine();
    }, Qt::BlockingQueuedConnection);
}

MacroEngine::~MacroEngine()
{
    if (m_runtime != nullptr)
    {
        QMetaObject::invokeMethod(m_runtime, [runtime = m_runtime]()
        {
            runtime->clearEngine();
            delete runtime;
        }, Qt::BlockingQueuedConnection);
        m_runtime = nullptr;
    }

    if (m_scriptThread != nullptr)
    {
        m_scriptThread->quit();
        m_scriptThread->wait();
    }
}

void MacroEngine::setSerialOpen(bool isOpen)
{
    m_isSerialOpen = isOpen;
    QMetaObject::invokeMethod(m_runtime, [this, isOpen]()
    {
        m_runtime->setSerialOpen(isOpen);
    }, Qt::QueuedConnection);
}

void MacroEngine::evaluateScript(const QString &script)
{
    QMetaObject::invokeMethod(m_runtime, [this, script]()
    {
        m_runtime->evaluateScript(script);
    }, Qt::QueuedConnection);
}

void MacroEngine::stop()
{
    QMetaObject::invokeMethod(m_runtime, [this]()
    {
        m_runtime->stop();
    }, Qt::QueuedConnection);
}

void MacroEngine::handleReceivedData(const QByteArray &data)
{
    QMetaObject::invokeMethod(m_runtime, [this, data]()
    {
        m_runtime->handleReceivedData(data);
    }, Qt::QueuedConnection);
}

void ScriptRuntime::evaluateScript(const QString &script)
{
    m_evaluationToken = armScriptTimeout(m_engine.get());
    const QJSValue result = m_engine->evaluate(script, QStringLiteral("macro.js"));
    m_evaluationToken->cancel();
    m_evaluationToken.reset();
    m_engine->setInterrupted(false);
    if (result.isError())
    {
        if (m_facade != nullptr)
        {
            emit m_facade->scriptError(QStringLiteral("%1:%2 %3")
                                       .arg(result.property(QStringLiteral("fileName")).toString())
                                       .arg(result.property(QStringLiteral("lineNumber")).toInt())
                                       .arg(result.toString()));
        }
        return;
    }

    if (m_facade != nullptr)
    {
        emit m_facade->scriptFinished();
    }
}

void ScriptRuntime::stop()
{
    if (m_engine != nullptr)
    {
        m_engine->setInterrupted(true);
    }
    if (m_evaluationToken != nullptr)
    {
        m_evaluationToken->cancel();
        m_evaluationToken.reset();
    }
    if (m_timerApi != nullptr)
    {
        m_timerApi->stopAll();
    }
    if (m_sysApi != nullptr)
    {
        m_sysApi->stopAll();
    }
    resetEngine();
    if (m_facade != nullptr)
    {
        emit m_facade->logMessage(QStringLiteral("[脚本] 已停止"));
    }
}

void ScriptRuntime::setSerialOpen(bool isOpen)
{
    m_isSerialOpen = isOpen;
    if (m_serialApi != nullptr)
    {
        m_serialApi->setOpen(isOpen);
    }
}

void ScriptRuntime::handleReceivedData(const QByteArray &data)
{
    if (m_serialApi != nullptr)
    {
        m_serialApi->dispatchReceive(data);
    }
}

void ScriptRuntime::clearEngine()
{
    if (m_evaluationToken != nullptr)
    {
        m_evaluationToken->cancel();
        m_evaluationToken.reset();
    }

    delete m_serialApi;
    delete m_loggerApi;
    delete m_timerApi;
    delete m_plotApi;
    delete m_consoleApi;
    delete m_sysApi;

    m_serialApi = nullptr;
    m_loggerApi = nullptr;
    m_timerApi = nullptr;
    m_plotApi = nullptr;
    m_consoleApi = nullptr;
    m_sysApi = nullptr;
    m_engine.reset();
}

void ScriptRuntime::resetEngine()
{
    clearEngine();

    m_engine = std::make_unique<QJSEngine>();
    m_serialApi = new ScriptSerialApi(m_engine.get(), this);
    m_loggerApi = new ScriptLoggerApi();
    m_loggerApi->setParent(this);
    m_timerApi = new ScriptTimerApi(m_engine.get(), this);
    m_plotApi = new ScriptPlotApi();
    m_plotApi->setParent(this);
    m_consoleApi = new ScriptConsoleApi();
    m_consoleApi->setParent(this);
    m_sysApi = new ScriptSysApi(m_engine.get(), this);
    m_serialApi->setOpen(m_isSerialOpen);

    connect(m_serialApi, &ScriptSerialApi::sendRequested, m_facade, &MacroEngine::sendRequested, Qt::QueuedConnection);
    connect(m_serialApi, &ScriptSerialApi::errorOccurred, m_facade, &MacroEngine::scriptError, Qt::QueuedConnection);
    connect(m_loggerApi, &ScriptLoggerApi::logMessage, m_facade, &MacroEngine::logMessage, Qt::QueuedConnection);
    connect(m_timerApi, &ScriptTimerApi::scriptError, m_facade, &MacroEngine::scriptError, Qt::QueuedConnection);
    connect(m_plotApi, &ScriptPlotApi::plotPointRequested, m_facade, &MacroEngine::plotPointRequested, Qt::QueuedConnection);
    connect(m_plotApi, &ScriptPlotApi::plotClearRequested, m_facade, &MacroEngine::plotClearRequested, Qt::QueuedConnection);
    connect(m_consoleApi, &ScriptConsoleApi::logMessage, m_facade, &MacroEngine::logMessage, Qt::QueuedConnection);
    connect(m_sysApi, &ScriptSysApi::scriptError, m_facade, &MacroEngine::scriptError, Qt::QueuedConnection);

    m_engine->globalObject().setProperty(QStringLiteral("serial"), m_engine->newQObject(m_serialApi));
    m_engine->globalObject().setProperty(QStringLiteral("logger"), m_engine->newQObject(m_loggerApi));
    m_engine->globalObject().setProperty(QStringLiteral("timer"), m_engine->newQObject(m_timerApi));
    m_engine->globalObject().setProperty(QStringLiteral("plot"), m_engine->newQObject(m_plotApi));
    m_engine->globalObject().setProperty(QStringLiteral("console"), m_engine->newQObject(m_consoleApi));
    m_engine->globalObject().setProperty(QStringLiteral("sys"), m_engine->newQObject(m_sysApi));
}

ScriptSerialApi::ScriptSerialApi(QJSEngine *engine, QObject *parent)
    : QObject(parent),
      m_engine(engine)
{
}

void ScriptSerialApi::setOpen(bool isOpen)
{
    m_isOpen = isOpen;
}

void ScriptSerialApi::dispatchReceive(const QByteArray &data)
{
    if (!m_receiveCallback.isCallable())
    {
        return;
    }

    QJSValueList args;
    args << QString::fromUtf8(data);
    args << HexUtils::toHexString(data);
    const QJSValue result = callWithTimeout(m_engine, m_receiveCallback, args);
    if (result.isError())
    {
        emit errorOccurred(result.toString());
    }
}

void ScriptSerialApi::send(const QString &text)
{
    emit sendRequested(text.toUtf8(), false);
}

void ScriptSerialApi::sendHex(const QString &hexText)
{
    QByteArray data;
    QString error;
    if (!HexUtils::parseHexString(hexText, &data, &error))
    {
        emit errorOccurred(error);
        return;
    }
    emit sendRequested(data, true);
}

bool ScriptSerialApi::isOpen() const
{
    return m_isOpen;
}

void ScriptSerialApi::onReceive(const QJSValue &callback)
{
    if (!callback.isCallable())
    {
        emit errorOccurred(QStringLiteral("serial.onReceive 需要函数参数"));
        return;
    }
    m_receiveCallback = callback;
}

void ScriptLoggerApi::trace(const QString &tag, const QString &message)
{
    write(QStringLiteral("TRACE"), tag, message);
}

void ScriptLoggerApi::debug(const QString &tag, const QString &message)
{
    write(QStringLiteral("DEBUG"), tag, message);
}

void ScriptLoggerApi::info(const QString &tag, const QString &message)
{
    write(QStringLiteral("INFO"), tag, message);
}

void ScriptLoggerApi::warn(const QString &tag, const QString &message)
{
    write(QStringLiteral("WARN"), tag, message);
}

void ScriptLoggerApi::error(const QString &tag, const QString &message)
{
    write(QStringLiteral("ERROR"), tag, message);
}

void ScriptLoggerApi::fatal(const QString &tag, const QString &message)
{
    write(QStringLiteral("FATAL"), tag, message);
}

void ScriptLoggerApi::write(const QString &level, const QString &tag, const QString &message)
{
    emit logMessage(QStringLiteral("%1 [%2] %3: %4")
                    .arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss.zzz")),
                         level, tag, message));
}

ScriptTimerApi::ScriptTimerApi(QJSEngine *engine, QObject *parent)
    : QObject(parent),
      m_engine(engine)
{
}

int ScriptTimerApi::once(int ms, const QJSValue &callback)
{
    return startTimer(ms, callback, true);
}

int ScriptTimerApi::loop(int ms, const QJSValue &callback)
{
    return startTimer(ms, callback, false);
}

void ScriptTimerApi::stop(int id)
{
    QTimer *timer = m_timers.take(id);
    if (timer != nullptr)
    {
        timer->stop();
        timer->deleteLater();
    }
}

bool ScriptTimerApi::isActive(int id) const
{
    return m_timers.contains(id) && m_timers.value(id)->isActive();
}

void ScriptTimerApi::stopAll()
{
    const QList<int> ids = m_timers.keys();
    for (int id : ids)
    {
        stop(id);
    }
}

int ScriptTimerApi::startTimer(int ms, const QJSValue &callback, bool singleShot)
{
    if (!callback.isCallable() || ms < 1)
    {
        return -1;
    }

    const int id = m_nextId++;
    auto *timer = new QTimer(this);
    timer->setSingleShot(singleShot);
    m_timers.insert(id, timer);
    connect(timer, &QTimer::timeout, this, [this, id, callback]() mutable
    {
        QJSValue callable = callback;
        const QJSValue result = callWithTimeout(m_engine, callable);
        if (result.isError())
        {
            emit scriptError(result.toString());
            stop(id);
        }
        if (m_timers.contains(id) && m_timers.value(id)->isSingleShot())
        {
            stop(id);
        }
    });
    timer->start(ms);
    return id;
}

void ScriptPlotApi::addPoint(double value, int lineIndex)
{
    emit plotPointRequested(value, lineIndex);
}

void ScriptPlotApi::clear(int lineIndex)
{
    emit plotClearRequested(lineIndex);
}

void ScriptConsoleApi::log(const QString &message)
{
    emit logMessage(QStringLiteral("[console] %1").arg(message));
}

ScriptSysApi::ScriptSysApi(QJSEngine *engine, QObject *parent)
    : QObject(parent),
      m_engine(engine)
{
}

void ScriptSysApi::taskInit(const QJSValue &callback)
{
    if (!callback.isCallable())
    {
        emit scriptError(QStringLiteral("sys.taskInit 需要回调函数"));
        return;
    }

    QTimer::singleShot(0, this, [this, callback]() mutable
    {
        QJSValue callable = callback;
        const QJSValue result = callWithTimeout(m_engine, callable);
        if (result.isError())
        {
            emit scriptError(result.toString());
        }
    });
}

void ScriptSysApi::wait(int ms)
{
    if (ms <= 0)
    {
        return;
    }

    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

QJSValue ScriptSysApi::waitUntil(const QString &id, int timeoutMs)
{
    if (m_stopped)
    {
        return QJSValue(false);
    }

    if (!m_waitPayloads.contains(id) || m_waitPayloads.value(id).isEmpty())
    {
        QEventLoop loop;
        QTimer timeout;
        timeout.setSingleShot(true);
        connect(this, &ScriptSysApi::messagePublished, &loop, [&loop, id](const QString &publishedId)
        {
            if (publishedId == id)
            {
                loop.quit();
            }
        });
        connect(this, &ScriptSysApi::sysStopped, &loop, &QEventLoop::quit);
        if (timeoutMs >= 0)
        {
            connect(&timeout, &QTimer::timeout, &loop, &QEventLoop::quit);
            timeout.start(timeoutMs);
        }
        loop.exec();
    }

    if (m_stopped || !m_waitPayloads.contains(id) || m_waitPayloads.value(id).isEmpty())
    {
        return QJSValue(false);
    }

    QJSValue payload = m_waitPayloads[id].takeFirst();
    if (payload.isUndefined())
    {
        return QJSValue(true);
    }
    return payload;
}

void ScriptSysApi::publish(const QString &id, const QJSValue &payload)
{
    if (m_stopped)
    {
        return;
    }

    m_waitPayloads[id].append(payload);
    const QList<QJSValue> callbacks = m_subscribers.value(id);
    for (QJSValue callback : callbacks)
    {
        QJSValueList args;
        args << payload;
        const QJSValue result = callWithTimeout(m_engine, callback, args);
        if (result.isError())
        {
            emit scriptError(result.toString());
        }
    }
    emit messagePublished(id);
}

void ScriptSysApi::subscribe(const QString &id, const QJSValue &callback)
{
    if (!callback.isCallable())
    {
        emit scriptError(QStringLiteral("sys.subscribe 需要回调函数"));
        return;
    }
    m_subscribers[id].append(callback);
}

void ScriptSysApi::unsubscribe(const QString &id)
{
    m_subscribers.remove(id);
}

void ScriptSysApi::stopAll()
{
    m_stopped = true;
    m_waitPayloads.clear();
    m_subscribers.clear();
    emit sysStopped();
}
