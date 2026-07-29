#include "core/MacroEngine.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QThread>

#include <cassert>
#include <functional>

namespace
{
bool waitFor(const std::function<bool()> &condition, int timeoutMs = 1000)
{
    QElapsedTimer timer;
    timer.start();
    while (!condition() && timer.elapsed() < timeoutMs)
    {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        QThread::msleep(1);
    }
    QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    return condition();
}
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    MacroEngine engine;
    QList<QByteArray> sentData;
    QList<bool> sentHexFlags;
    QStringList logs;
    QStringList errors;
    QList<QPair<double, int>> points;
    QList<int> clearedLines;
    bool finished = false;

    QObject::connect(&engine, &MacroEngine::sendRequested, &app, [&](const QByteArray &data, bool isHex)
    {
        sentData.append(data);
        sentHexFlags.append(isHex);
    });
    QObject::connect(&engine, &MacroEngine::logMessage, &app, [&](const QString &message)
    {
        logs.append(message);
    });
    QObject::connect(&engine, &MacroEngine::scriptError, &app, [&](const QString &message)
    {
        errors.append(message);
    });
    QObject::connect(&engine, &MacroEngine::plotPointRequested, &app, [&](double value, int lineIndex)
    {
        points.append(qMakePair(value, lineIndex));
    });
    QObject::connect(&engine, &MacroEngine::plotClearRequested, &app, [&](int lineIndex)
    {
        clearedLines.append(lineIndex);
    });
    QObject::connect(&engine, &MacroEngine::scriptFinished, &app, [&]()
    {
        finished = true;
    });

    engine.setSerialOpen(true);
    engine.evaluateScript(QStringLiteral(
        "console.log(serial.isOpen() ? 'open' : 'closed');\n"
        "logger.info('unit', 'started');\n"
        "serial.send('abc');\n"
        "serial.sendHex('0A FF');\n"
        "plot.addPoint(12.5, 2);\n"
        "plot.clear(2);\n"
        "serial.onReceive(function(text, hex) {\n"
        "    logger.info('rx', text + ':' + hex);\n"
        "    serial.send(text);\n"
        "});\n"));

    assert(waitFor([&]() { return finished && sentData.size() >= 2 && logs.size() >= 2 && points.size() == 1 && clearedLines.size() == 1; }));
    assert(errors.isEmpty());
    assert(sentData.at(0) == QByteArray("abc", 3));
    assert(!sentHexFlags.at(0));
    assert(sentData.at(1) == QByteArray::fromHex("0AFF"));
    assert(sentHexFlags.at(1));
    assert(logs.join(QLatin1Char('\n')).contains(QStringLiteral("[console] open")));
    assert(points.at(0).first == 12.5);
    assert(points.at(0).second == 2);
    assert(clearedLines.at(0) == 2);

    engine.handleReceivedData(QByteArray("RX", 2));
    assert(waitFor([&]() { return sentData.size() == 3; }));
    assert(sentData.at(2) == QByteArray("RX", 2));
    assert(logs.join(QLatin1Char('\n')).contains(QStringLiteral("RX:52 58")));

    finished = false;
    engine.evaluateScript(QStringLiteral(
        "sys.subscribe('READY', function(payload) {\n"
        "    logger.info('sub', payload);\n"
        "});\n"
        "sys.taskInit(function() {\n"
        "    var payload = sys.waitUntil('READY', 500);\n"
        "    logger.info('wait', payload);\n"
        "});\n"
        "timer.once(10, function() {\n"
        "    logger.info('timer', 'once');\n"
        "    sys.publish('READY', 'payload');\n"
        "});\n"
        "var loopId = timer.loop(20, function() {\n"
        "    logger.info('timer', 'loop');\n"
        "    timer.stop(loopId);\n"
        "    logger.info('timer', 'active=' + timer.isActive(loopId));\n"
        "});\n"));
    assert(waitFor([&]()
    {
        const QString joined = logs.join(QLatin1Char('\n'));
        return finished
            && joined.contains(QStringLiteral("timer: once"))
            && joined.contains(QStringLiteral("timer: loop"))
            && joined.contains(QStringLiteral("timer: active=false"))
            && joined.contains(QStringLiteral("sub: payload"))
            && joined.contains(QStringLiteral("wait: payload"));
    }, 2000));

    engine.evaluateScript(QStringLiteral("serial.sendHex('not hex');"));
    assert(waitFor([&]() { return !errors.isEmpty(); }));

    const int timerErrorCountBeforeLoop = errors.size();
    finished = false;
    engine.evaluateScript(QStringLiteral(
        "timer.once(10, function() {\n"
        "    while (true) {}\n"
        "});\n"));
    assert(waitFor([&]() { return errors.size() > timerErrorCountBeforeLoop; }, 5000));

    finished = false;
    engine.evaluateScript(QStringLiteral("logger.info('after', 'timer');"));
    assert(waitFor([&]()
    {
        return finished && logs.join(QLatin1Char('\n')).contains(QStringLiteral("after: timer"));
    }));

    const int errorCountBeforeLoop = errors.size();
    finished = false;
    engine.evaluateScript(QStringLiteral("while (true) {}"));
    assert(waitFor([&]() { return errors.size() > errorCountBeforeLoop; }, 5000));
    assert(!finished);

    return 0;
}
