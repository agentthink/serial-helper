#include "core/TestScenarioRunner.h"

#include <QCoreApplication>

#include <cassert>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    TestScenarioRunner runner;
    const QString scenario = QStringLiteral(
        "[{\"name\":\"AT握手\",\"send\":\"AT\\r\\n\",\"expect\":\"OK\",\"timeoutMs\":1000}]");
    QString errorMessage;
    assert(runner.loadFromJson(scenario, &errorMessage));
    assert(runner.steps().size() == 1);

    QByteArray sentData;
    bool sentAsHex = true;
    bool finished = false;
    bool passed = false;
    QObject::connect(&runner, &TestScenarioRunner::sendRequested, &app,
                     [&](const QByteArray &data, bool isHex)
    {
        sentData = data;
        sentAsHex = isHex;
    });
    QObject::connect(&runner, &TestScenarioRunner::finished, &app, [&](bool ok)
    {
        finished = true;
        passed = ok;
    });

    runner.start();
    assert(sentData == QByteArray("AT\r\n", 4));
    assert(!sentAsHex);
    runner.handleReceivedData(QByteArray("OK\r\n", 4));
    assert(finished);
    assert(passed);
    assert(runner.reportText().contains(QStringLiteral("测试完成：通过")));

    const QString hexScenario = QStringLiteral(
        "[{\"name\":\"HEX校验\",\"send\":\"01 03\",\"sendHex\":true,"
        "\"expect\":\"01 03 02\",\"expectHex\":true}]");
    assert(runner.loadFromJson(hexScenario, &errorMessage));
    assert(runner.steps().at(0).sendData == QByteArray::fromHex("0103"));
    assert(runner.steps().at(0).expectData == QByteArray::fromHex("010302"));

    return 0;
}

