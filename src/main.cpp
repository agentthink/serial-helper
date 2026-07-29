#include "app/Application.h"
#include "ui/MacroEditView.h"
#include "ui/MainWindow.h"
#include "ui/ProtocolView.h"
#include "ui/ReceiveView.h"
#include "ui/SendView.h"
#include "ui/SessionView.h"
#include "ui/StatusBar.h"
#include "ui/TabManager.h"
#include "ui/WaveformView.h"

#include <QAction>
#include <QApplication>
#include <QDateTime>
#include <QGroupBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QToolBar>

namespace
{
bool hasAction(const QToolBar *toolbar, const QString &text)
{
    for (QAction *action : toolbar->actions())
    {
        if (action->text() == text && !action->toolTip().isEmpty())
        {
            return true;
        }
    }
    return false;
}

bool allButtonsHaveTooltips(const QWidget &window)
{
    for (QPushButton *button : window.findChildren<QPushButton *>())
    {
        if (button->toolTip().isEmpty())
        {
            return false;
        }
    }
    return true;
}

bool plainTextContains(const QWidget &root, const QString &needle)
{
    for (QPlainTextEdit *editor : root.findChildren<QPlainTextEdit *>())
    {
        if (editor->toPlainText().contains(needle))
        {
            return true;
        }
    }
    return false;
}

bool smokeMainShell(const MainWindow &window)
{
    if (window.windowTitle() != QStringLiteral("串口调试助手"))
    {
        return false;
    }
    if (window.minimumSize().width() != 800 || window.minimumSize().height() != 600)
    {
        return false;
    }
    if (qobject_cast<TabManager *>(window.centralWidget()) == nullptr)
    {
        return false;
    }
    if (window.findChild<StatusBar *>() == nullptr)
    {
        return false;
    }

    const QList<QToolBar *> toolbars = window.findChildren<QToolBar *>();
    if (toolbars.size() != 1)
    {
        return false;
    }
    const QToolBar *toolbar = toolbars.at(0);
    if (!hasAction(toolbar, QStringLiteral("新建会话"))
        || !hasAction(toolbar, QStringLiteral("刷新串口"))
        || !hasAction(toolbar, QStringLiteral("保存设置")))
    {
        return false;
    }

    bool hasSerialSettings = false;
    bool hasOpenButton = false;
    for (QGroupBox *groupBox : window.findChildren<QGroupBox *>())
    {
        hasSerialSettings = hasSerialSettings || groupBox->title() == QStringLiteral("串口设置");
    }
    for (QPushButton *button : window.findChildren<QPushButton *>())
    {
        hasOpenButton = hasOpenButton || button->text() == QStringLiteral("打开串口");
    }
    return hasSerialSettings && hasOpenButton && allButtonsHaveTooltips(window);
}

bool smokeSessionPanels(SessionView *session)
{
    return session != nullptr
        && session->findChild<ReceiveView *>() != nullptr
        && session->findChild<SendView *>() != nullptr
        && session->findChild<ProtocolView *>() != nullptr
        && session->findChild<MacroEditView *>() != nullptr
        && session->findChild<WaveformView *>() != nullptr;
}

bool smokeOfflineWorkflow(SessionView *session)
{
    auto *receiveView = session->findChild<ReceiveView *>();
    auto *sendView = session->findChild<SendView *>();
    auto *protocolView = session->findChild<ProtocolView *>();
    auto *macroView = session->findChild<MacroEditView *>();
    auto *waveformView = session->findChild<WaveformView *>();
    bool sent = false;

    QObject::connect(sendView, &SendView::sendRequested, session, [&](const QString &text, bool isHex)
    {
        sent = text == QStringLiteral("AT") && !isHex;
    });
    sendView->setHistory({QStringLiteral("AT")});
    sendView->setSendingEnabled(true);
    sendView->sendCurrent();
    if (!sent)
    {
        return false;
    }

    const QDateTime stamp(QDate(2026, 5, 20), QTime(10, 11, 12, 13));
    receiveView->appendReceivedFrame({QByteArray("OK", 2), stamp, false});
    receiveView->appendSentFrame({QByteArray("AT", 2), stamp, false});
    protocolView->appendData(QByteArray("ABC", 3));
    waveformView->appendPoint(12.5, 0);
    macroView->appendLog(QStringLiteral("smoke"));

    return receiveView->text().contains(QStringLiteral("[RX] OK"))
        && receiveView->text().contains(QStringLiteral("[TX] AT"))
        && plainTextContains(*protocolView, QStringLiteral("41 42 43"))
        && macroView->loadScriptFile(QStringLiteral("example.js"))
        && macroView->scriptText().contains(QStringLiteral("serial"));
}

bool runSmokeTest()
{
    MainWindow window;
    if (!smokeMainShell(window))
    {
        return false;
    }

    auto *tabManager = qobject_cast<TabManager *>(window.centralWidget());
    if (tabManager == nullptr || tabManager->count() < 1)
    {
        return false;
    }

    auto *session = qobject_cast<SessionView *>(tabManager->widget(0));
    return smokeSessionPanels(session) && smokeOfflineWorkflow(session);
}
}

int main(int argc, char *argv[])
{
    Application app(argc, argv);
    if (QCoreApplication::arguments().contains(QStringLiteral("--smoke-test")))
    {
        return runSmokeTest() ? 0 : 1;
    }

    MainWindow window;
    window.show();

    return app.exec();
}
