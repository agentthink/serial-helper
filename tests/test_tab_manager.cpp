#include "ui/TabManager.h"

#include <QApplication>
#include <QMainWindow>

#include "ui/ReceiveView.h"
#include "ui/SessionView.h"
#include "ui/StatusBar.h"

#include <cassert>

namespace
{
QMainWindow *findDetachedWindow(const QList<QWidget *> &before)
{
    for (QWidget *widget : QApplication::topLevelWidgets())
    {
        if (before.contains(widget))
        {
            continue;
        }

        auto *window = qobject_cast<QMainWindow *>(widget);
        if (window != nullptr && window->centralWidget() != nullptr)
        {
            return window;
        }
    }
    return nullptr;
}
}

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);

    StatusBar statusBar;
    TabManager manager(&statusBar);

    assert(manager.count() == 1);
    assert(manager.tabsClosable());
    assert(manager.isMovable());
    assert(manager.tabText(0) == QStringLiteral("会话 1"));
    assert(qobject_cast<SessionView *>(manager.widget(0)) != nullptr);

    manager.closeSession(0);
    assert(manager.count() == 1);

    manager.addSession();
    manager.addSession();
    manager.addSession();
    manager.addSession();
    assert(manager.count() == 5);
    assert(manager.currentIndex() == 4);
    assert(manager.tabText(1) == QStringLiteral("会话 2"));
    assert(manager.tabText(2) == QStringLiteral("会话 3"));
    assert(manager.tabText(4) == QStringLiteral("会话 5"));

    manager.closeSession(1);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    assert(manager.count() == 4);
    assert(manager.tabText(1) == QStringLiteral("会话 3"));

    auto *firstSession = qobject_cast<SessionView *>(manager.widget(0));
    auto *secondSession = qobject_cast<SessionView *>(manager.widget(1));
    assert(firstSession != nullptr);
    assert(secondSession != nullptr);
    auto *firstReceiveView = firstSession->findChild<ReceiveView *>();
    auto *secondReceiveView = secondSession->findChild<ReceiveView *>();
    assert(firstReceiveView != nullptr);
    assert(secondReceiveView != nullptr);
    firstReceiveView->appendSystemLine(QStringLiteral("short"));
    secondReceiveView->appendSystemLine(QStringLiteral("long long long long"));
    manager.compactLargestSession();
    assert(!firstReceiveView->text().contains(QStringLiteral("接收缓冲区已压缩")));
    assert(secondReceiveView->text().contains(QStringLiteral("接收缓冲区已压缩")));

    const QList<QWidget *> beforeDetach = QApplication::topLevelWidgets();
    manager.detachSession(1);
    assert(manager.count() == 3);

    QMainWindow *detachedWindow = findDetachedWindow(beforeDetach);
    assert(detachedWindow != nullptr);
    assert(detachedWindow->windowTitle() == QStringLiteral("会话 3"));
    assert(qobject_cast<SessionView *>(detachedWindow->centralWidget()) != nullptr);
    detachedWindow->close();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

    return 0;
}
