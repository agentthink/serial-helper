#include "ui/MacroEditView.h"
#include "ui/ReceiveView.h"
#include "ui/SendView.h"

#include <QApplication>
#include <QCheckBox>
#include <QChronoTimer>
#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QLineEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <gtest/gtest.h>

namespace
{
QComboBox *findLineEndingCombo(SendView &view)
{
    const QList<QComboBox *> combos = view.findChildren<QComboBox *>();
    for (QComboBox *combo : combos)
    {
        if (combo->findData(QStringLiteral("crlf")) >= 0)
        {
            return combo;
        }
    }
    return nullptr;
}

QCheckBox *findCheckBox(SendView &view, const QString &text)
{
    for (QCheckBox *checkBox : view.findChildren<QCheckBox *>())
    {
        if (checkBox->text() == text)
        {
            return checkBox;
        }
    }
    return nullptr;
}

QList<QPushButton *> findQuickButtons(SendView &view)
{
    QList<QPushButton *> result;
    for (QPushButton *button : view.findChildren<QPushButton *>())
    {
        if (button->toolTip().startsWith(QStringLiteral("Ctrl+")))
        {
            result.append(button);
        }
    }
    return result;
}
}

TEST(SendReceiveViewsTest, SendsWithModesAndRendersReceiveHistory)
{
    QFile::remove(QCoreApplication::applicationDirPath() + QStringLiteral("/ComAssistant.json"));

    SendView sendView;
    QList<QPair<QString, bool>> sent;
    QObject::connect(&sendView, &SendView::sendRequested, qApp, [&](const QString &text, bool isHex)
    {
        sent.append(qMakePair(text, isHex));
    });

    sendView.setHistory({QStringLiteral("AT")});
    sendView.setSendingEnabled(true);
    QComboBox *lineEnding = findLineEndingCombo(sendView);
    ASSERT_NE(lineEnding, nullptr);
    lineEnding->setCurrentIndex(lineEnding->findData(QStringLiteral("crlf")));

    sendView.setHexMode(false);
    sendView.sendCurrent();
    ASSERT_EQ(sent.size(), 1);
    EXPECT_EQ(sent.at(0).first, QStringLiteral("AT\r\n"));
    EXPECT_FALSE(sent.at(0).second);

    sendView.setHexMode(true);
    sendView.sendCurrent();
    ASSERT_EQ(sent.size(), 2);
    EXPECT_EQ(sent.at(1).first, QStringLiteral("AT"));
    EXPECT_TRUE(sent.at(1).second);

    const QList<QPushButton *> quickButtons = findQuickButtons(sendView);
    ASSERT_EQ(quickButtons.size(), 9);
    EXPECT_EQ(quickButtons.at(0)->text(), QStringLiteral("问候"));
    EXPECT_TRUE(quickButtons.at(0)->toolTip().contains(QStringLiteral("Ctrl+1")));
    EXPECT_TRUE(quickButtons.at(8)->toolTip().contains(QStringLiteral("Ctrl+9")));

    sendView.triggerQuickSend(1);
    ASSERT_EQ(sent.size(), 3);
    EXPECT_EQ(sent.at(2).first, QStringLiteral("0D 0A"));
    EXPECT_TRUE(sent.at(2).second);

    auto *timedSend = findCheckBox(sendView, QStringLiteral("定时发送"));
    auto *intervalEdit = sendView.findChild<QLineEdit *>(QStringLiteral("timedIntervalEdit"));
    auto *intervalUnit = sendView.findChild<QComboBox *>(QStringLiteral("timedIntervalUnitCombo"));
    auto *confirmInterval = sendView.findChild<QPushButton *>(QStringLiteral("confirmTimedIntervalButton"));
    auto *timer = sendView.findChild<QChronoTimer *>();
    ASSERT_NE(timedSend, nullptr);
    ASSERT_NE(intervalEdit, nullptr);
    ASSERT_NE(intervalUnit, nullptr);
    ASSERT_NE(confirmInterval, nullptr);
    ASSERT_NE(timer, nullptr);
    intervalEdit->setText(QStringLiteral("2"));
    EXPECT_EQ(sendView.timedIntervalUs(), 1000000);
    confirmInterval->click();
    EXPECT_EQ(sendView.timedIntervalUs(), 2000);
    intervalUnit->setCurrentText(QStringLiteral("us"));
    intervalEdit->setText(QStringLiteral("250"));
    EXPECT_EQ(sendView.timedIntervalUs(), 2000);
    confirmInterval->click();
    EXPECT_EQ(sendView.timedIntervalUs(), 250);
    timedSend->setChecked(true);
    EXPECT_TRUE(timer->isActive());

    sendView.setSendingEnabled(false);
    EXPECT_FALSE(timer->isActive());
    const int sentAfterDisable = sent.size();
    sendView.sendCurrent();
    sendView.triggerQuickSend(0);
    EXPECT_EQ(sent.size(), sentAfterDisable);

    ReceiveView receiveView;
    ReceivedFrame rx;
    rx.rawData = QByteArray("Hi\x01", 3);
    rx.timestamp = QDateTime(QDate(2026, 5, 20), QTime(12, 30, 45, 123));

    SendFrame tx;
    tx.rawData = QByteArray("OK", 2);
    tx.timestamp = QDateTime(QDate(2026, 5, 20), QTime(12, 30, 46, 456));

    receiveView.appendReceivedFrame(rx);
    receiveView.appendSentFrame(tx);
    EXPECT_TRUE(receiveView.text().contains(QStringLiteral("[12:30:45.123] [RX] Hi.")));
    EXPECT_TRUE(receiveView.text().contains(QStringLiteral("[12:30:46.456] [TX] OK")));

    receiveView.setHexMode(true);
    EXPECT_TRUE(receiveView.text().contains(QStringLiteral("[12:30:45.123] [RX] 48 69 01")));
    EXPECT_TRUE(receiveView.text().contains(QStringLiteral("[12:30:46.456] [TX] 4F 4B")));

    receiveView.setTimestampVisible(false);
    EXPECT_TRUE(receiveView.text().contains(QStringLiteral("[RX] 48 69 01")));
    EXPECT_FALSE(receiveView.text().contains(QStringLiteral("12:30:45.123")));

    receiveView.setHexMode(false);
    receiveView.setFilterKeyword(QStringLiteral("OK"));
    receiveView.setFilterEnabled(true);
    EXPECT_FALSE(receiveView.text().contains(QStringLiteral("[RX] Hi.")));
    EXPECT_TRUE(receiveView.text().contains(QStringLiteral("[TX] OK")));

    receiveView.setFilterEnabled(false);
    receiveView.setIgnoreMatches(true);
    EXPECT_TRUE(receiveView.text().contains(QStringLiteral("[RX] Hi.")));
    EXPECT_FALSE(receiveView.text().contains(QStringLiteral("[TX] OK")));

    receiveView.setIgnoreMatches(false);
    receiveView.setFilterKeyword(QString());
    receiveView.setHexMode(true);

    QTemporaryDir tempDir;
    ASSERT_TRUE(tempDir.isValid());
    const QString textPath = tempDir.filePath(QStringLiteral("receive.txt"));
    const QString hexPath = tempDir.filePath(QStringLiteral("receive.hex"));
    EXPECT_TRUE(receiveView.saveToPath(textPath));
    EXPECT_TRUE(receiveView.saveToPath(hexPath));
    EXPECT_FALSE(receiveView.saveToPath(QString()));

    QFile textFile(textPath);
    ASSERT_TRUE(textFile.open(QIODevice::ReadOnly | QIODevice::Text));
    const QString savedText = QString::fromUtf8(textFile.readAll());
    EXPECT_TRUE(savedText.contains(QStringLiteral("[RX] 48 69 01")));
    EXPECT_TRUE(savedText.contains(QStringLiteral("[TX] 4F 4B")));

    QFile hexFile(hexPath);
    ASSERT_TRUE(hexFile.open(QIODevice::ReadOnly | QIODevice::Text));
    const QString savedHex = QString::fromUtf8(hexFile.readAll());
    EXPECT_TRUE(savedHex.contains(QStringLiteral("[RX] 48 69 01")));
    EXPECT_TRUE(savedHex.contains(QStringLiteral("[TX] 4F 4B")));
    EXPECT_FALSE(savedHex.contains(QStringLiteral("Hi.")));

    receiveView.clear();
    EXPECT_TRUE(receiveView.text().isEmpty());
}

TEST(SendReceiveViewsTest, MacroScriptsLoadOnlyFromScriptsDirectory)
{
    const QString scriptDirPath = QCoreApplication::applicationDirPath() + QStringLiteral("/scripts");
    ASSERT_TRUE(QDir().mkpath(scriptDirPath));
    QFile scriptFile(scriptDirPath + QStringLiteral("/example.js"));
    ASSERT_TRUE(scriptFile.open(QIODevice::WriteOnly | QIODevice::Text));
    scriptFile.write("console.log('loaded');\n");
    scriptFile.close();

    MacroEditView macroView;
    EXPECT_TRUE(macroView.loadScriptFile(QStringLiteral("example.js")));
    EXPECT_TRUE(macroView.scriptText().contains(QStringLiteral("loaded")));
    EXPECT_FALSE(macroView.loadScriptFile(QStringLiteral("../example.js")));
    EXPECT_FALSE(macroView.loadScriptFile(scriptFile.fileName()));
}

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
