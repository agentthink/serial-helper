#include "ui/TabManager.h"

#include <QApplication>
#include <QMainWindow>

#include "ui/ReceiveView.h"
#include "ui/SessionView.h"
#include "ui/StatusBar.h"

#include <gtest/gtest.h>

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

TEST(TabManagerTest, AddsClosesAndDetachesSessions)
{
    StatusBar statusBar;
    TabManager manager(&statusBar);

    ASSERT_EQ(manager.count(), 1);
    EXPECT_TRUE(manager.tabsClosable());
    EXPECT_TRUE(manager.isMovable());
    EXPECT_EQ(manager.tabText(0), QStringLiteral("会话 1"));
    EXPECT_NE(qobject_cast<SessionView *>(manager.widget(0)), nullptr);

    manager.closeSession(0);
    EXPECT_EQ(manager.count(), 1);

    manager.addSession();
    manager.addSession();
    manager.addSession();
    manager.addSession();
    ASSERT_EQ(manager.count(), 5);
    EXPECT_EQ(manager.currentIndex(), 4);
    EXPECT_EQ(manager.tabText(1), QStringLiteral("会话 2"));
    EXPECT_EQ(manager.tabText(2), QStringLiteral("会话 3"));
    EXPECT_EQ(manager.tabText(4), QStringLiteral("会话 5"));

    manager.closeSession(1);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    ASSERT_EQ(manager.count(), 4);
    EXPECT_EQ(manager.tabText(1), QStringLiteral("会话 3"));

    auto *firstSession = qobject_cast<SessionView *>(manager.widget(0));
    auto *secondSession = qobject_cast<SessionView *>(manager.widget(1));
    ASSERT_NE(firstSession, nullptr);
    ASSERT_NE(secondSession, nullptr);
    auto *firstReceiveView = firstSession->findChild<ReceiveView *>();
    auto *secondReceiveView = secondSession->findChild<ReceiveView *>();
    ASSERT_NE(firstReceiveView, nullptr);
    ASSERT_NE(secondReceiveView, nullptr);
    firstReceiveView->appendSystemLine(QStringLiteral("short"));
    secondReceiveView->appendSystemLine(QStringLiteral("long long long long"));
    manager.compactLargestSession();
    EXPECT_FALSE(firstReceiveView->text().contains(QStringLiteral("接收缓冲区已压缩")));
    EXPECT_TRUE(secondReceiveView->text().contains(QStringLiteral("接收缓冲区已压缩")));

    const QList<QWidget *> beforeDetach = QApplication::topLevelWidgets();
    manager.detachSession(1);
    EXPECT_EQ(manager.count(), 3);

    QMainWindow *detachedWindow = findDetachedWindow(beforeDetach);
    ASSERT_NE(detachedWindow, nullptr);
    EXPECT_EQ(detachedWindow->windowTitle(), QStringLiteral("会话 3"));
    EXPECT_NE(qobject_cast<SessionView *>(detachedWindow->centralWidget()), nullptr);
    detachedWindow->close();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
