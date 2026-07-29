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
#include <cassert>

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

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    QFile::remove(QCoreApplication::applicationDirPath() + QStringLiteral("/ComAssistant.json"));

    SendView sendView;
    QList<QPair<QString, bool>> sent;
    QObject::connect(&sendView, &SendView::sendRequested, &app, [&](const QString &text, bool isHex)
    {
        sent.append(qMakePair(text, isHex));
    });

    sendView.setHistory({QStringLiteral("AT")});
    sendView.setSendingEnabled(true);
    QComboBox *lineEnding = findLineEndingCombo(sendView);
    assert(lineEnding != nullptr);
    lineEnding->setCurrentIndex(lineEnding->findData(QStringLiteral("crlf")));

    sendView.setHexMode(false);
    sendView.sendCurrent();
    assert(sent.size() == 1);
    assert(sent.at(0).first == QStringLiteral("AT\r\n"));
    assert(!sent.at(0).second);

    sendView.setHexMode(true);
    sendView.sendCurrent();
    assert(sent.size() == 2);
    assert(sent.at(1).first == QStringLiteral("AT"));
    assert(sent.at(1).second);

    const QList<QPushButton *> quickButtons = findQuickButtons(sendView);
    assert(quickButtons.size() == 9);
    assert(quickButtons.at(0)->text() == QStringLiteral("问候"));
    assert(quickButtons.at(0)->toolTip().contains(QStringLiteral("Ctrl+1")));
    assert(quickButtons.at(8)->toolTip().contains(QStringLiteral("Ctrl+9")));

    sendView.triggerQuickSend(1);
    assert(sent.size() == 3);
    assert(sent.at(2).first == QStringLiteral("0D 0A"));
    assert(sent.at(2).second);

    auto *timedSend = findCheckBox(sendView, QStringLiteral("定时发送"));
    auto *intervalEdit = sendView.findChild<QLineEdit *>(QStringLiteral("timedIntervalEdit"));
    auto *intervalUnit = sendView.findChild<QComboBox *>(QStringLiteral("timedIntervalUnitCombo"));
    auto *confirmInterval = sendView.findChild<QPushButton *>(QStringLiteral("confirmTimedIntervalButton"));
    auto *timer = sendView.findChild<QChronoTimer *>();
    assert(timedSend != nullptr);
    assert(intervalEdit != nullptr);
    assert(intervalUnit != nullptr);
    assert(confirmInterval != nullptr);
    assert(timer != nullptr);
    intervalEdit->setText(QStringLiteral("2"));
    assert(sendView.timedIntervalUs() == 1000000);
    confirmInterval->click();
    assert(sendView.timedIntervalUs() == 2000);
    intervalUnit->setCurrentText(QStringLiteral("us"));
    intervalEdit->setText(QStringLiteral("250"));
    assert(sendView.timedIntervalUs() == 2000);
    confirmInterval->click();
    assert(sendView.timedIntervalUs() == 250);
    timedSend->setChecked(true);
    assert(timer->isActive());

    sendView.setSendingEnabled(false);
    assert(!timer->isActive());
    const int sentAfterDisable = sent.size();
    sendView.sendCurrent();
    sendView.triggerQuickSend(0);
    assert(sent.size() == sentAfterDisable);

    ReceiveView receiveView;
    ReceivedFrame rx;
    rx.rawData = QByteArray("Hi\x01", 3);
    rx.timestamp = QDateTime(QDate(2026, 5, 20), QTime(12, 30, 45, 123));

    SendFrame tx;
    tx.rawData = QByteArray("OK", 2);
    tx.timestamp = QDateTime(QDate(2026, 5, 20), QTime(12, 30, 46, 456));

    receiveView.appendReceivedFrame(rx);
    receiveView.appendSentFrame(tx);
    assert(receiveView.text().contains(QStringLiteral("[12:30:45.123] [RX] Hi.")));
    assert(receiveView.text().contains(QStringLiteral("[12:30:46.456] [TX] OK")));

    receiveView.setHexMode(true);
    assert(receiveView.text().contains(QStringLiteral("[12:30:45.123] [RX] 48 69 01")));
    assert(receiveView.text().contains(QStringLiteral("[12:30:46.456] [TX] 4F 4B")));

    receiveView.setTimestampVisible(false);
    assert(receiveView.text().contains(QStringLiteral("[RX] 48 69 01")));
    assert(!receiveView.text().contains(QStringLiteral("12:30:45.123")));

    receiveView.setHexMode(false);
    receiveView.setFilterKeyword(QStringLiteral("OK"));
    receiveView.setFilterEnabled(true);
    assert(!receiveView.text().contains(QStringLiteral("[RX] Hi.")));
    assert(receiveView.text().contains(QStringLiteral("[TX] OK")));

    receiveView.setFilterEnabled(false);
    receiveView.setIgnoreMatches(true);
    assert(receiveView.text().contains(QStringLiteral("[RX] Hi.")));
    assert(!receiveView.text().contains(QStringLiteral("[TX] OK")));

    receiveView.setIgnoreMatches(false);
    receiveView.setFilterKeyword(QString());
    receiveView.setHexMode(true);

    QTemporaryDir tempDir;
    assert(tempDir.isValid());
    const QString textPath = tempDir.filePath(QStringLiteral("receive.txt"));
    const QString hexPath = tempDir.filePath(QStringLiteral("receive.hex"));
    assert(receiveView.saveToPath(textPath));
    assert(receiveView.saveToPath(hexPath));
    assert(!receiveView.saveToPath(QString()));

    QFile textFile(textPath);
    assert(textFile.open(QIODevice::ReadOnly | QIODevice::Text));
    const QString savedText = QString::fromUtf8(textFile.readAll());
    assert(savedText.contains(QStringLiteral("[RX] 48 69 01")));
    assert(savedText.contains(QStringLiteral("[TX] 4F 4B")));

    QFile hexFile(hexPath);
    assert(hexFile.open(QIODevice::ReadOnly | QIODevice::Text));
    const QString savedHex = QString::fromUtf8(hexFile.readAll());
    assert(savedHex.contains(QStringLiteral("[RX] 48 69 01")));
    assert(savedHex.contains(QStringLiteral("[TX] 4F 4B")));
    assert(!savedHex.contains(QStringLiteral("Hi.")));

    receiveView.clear();
    assert(receiveView.text().isEmpty());

    const QString scriptDirPath = QCoreApplication::applicationDirPath() + QStringLiteral("/scripts");
    QDir().mkpath(scriptDirPath);
    QFile scriptFile(scriptDirPath + QStringLiteral("/example.js"));
    assert(scriptFile.open(QIODevice::WriteOnly | QIODevice::Text));
    scriptFile.write("console.log('loaded');\n");
    scriptFile.close();

    MacroEditView macroView;
    assert(macroView.loadScriptFile(QStringLiteral("example.js")));
    assert(macroView.scriptText().contains(QStringLiteral("loaded")));
    assert(!macroView.loadScriptFile(QStringLiteral("../example.js")));
    assert(!macroView.loadScriptFile(scriptFile.fileName()));

    return 0;
}
