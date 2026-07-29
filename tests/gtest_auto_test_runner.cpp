#include "core/TestScenarioRunner.h"

#include <QCoreApplication>

#include <gtest/gtest.h>

TEST(TestScenarioRunnerTest, RunsAsciiExpectation)
{
    TestScenarioRunner runner;
    const QString scenario = QStringLiteral(
        "[{\"name\":\"AT握手\",\"send\":\"AT\\r\\n\",\"expect\":\"OK\",\"timeoutMs\":1000}]");
    QString errorMessage;
    ASSERT_TRUE(runner.loadFromJson(scenario, &errorMessage)) << errorMessage.toStdString();
    ASSERT_EQ(runner.steps().size(), 1);

    QByteArray sentData;
    bool sentAsHex = true;
    bool finished = false;
    bool passed = false;
    QObject::connect(&runner, &TestScenarioRunner::sendRequested, qApp,
                     [&](const QByteArray &data, bool isHex)
    {
        sentData = data;
        sentAsHex = isHex;
    });
    QObject::connect(&runner, &TestScenarioRunner::finished, qApp, [&](bool ok)
    {
        finished = true;
        passed = ok;
    });

    runner.start();
    EXPECT_EQ(sentData, QByteArray("AT\r\n", 4));
    EXPECT_FALSE(sentAsHex);
    runner.handleReceivedData(QByteArray("OK\r\n", 4));
    EXPECT_TRUE(finished);
    EXPECT_TRUE(passed);
    EXPECT_TRUE(runner.reportText().contains(QStringLiteral("测试完成：通过")));
}

TEST(TestScenarioRunnerTest, ParsesHexSteps)
{
    TestScenarioRunner runner;
    const QString scenario = QStringLiteral(
        "[{\"name\":\"HEX校验\",\"send\":\"01 03\",\"sendHex\":true,"
        "\"expect\":\"01 03 02\",\"expectHex\":true}]");
    QString errorMessage;
    ASSERT_TRUE(runner.loadFromJson(scenario, &errorMessage)) << errorMessage.toStdString();
    EXPECT_EQ(runner.steps().at(0).sendData, QByteArray::fromHex("0103"));
    EXPECT_EQ(runner.steps().at(0).expectData, QByteArray::fromHex("010302"));
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

