#include "ui/StatusBar.h"

#include <QApplication>

#include <gtest/gtest.h>

TEST(StatusBarTest, FormatsPortCountersLogAndErrors)
{
    StatusBar statusBar;
    EXPECT_FALSE(statusBar.portStatusText().isEmpty());
    EXPECT_TRUE(statusBar.counterText().contains(QStringLiteral("0 B")));
    EXPECT_FALSE(statusBar.logStatusText().isEmpty());

    statusBar.setPortStatus(QStringLiteral("Connected (COM7)"), true);
    EXPECT_EQ(statusBar.portStatusText(), QStringLiteral("Connected (COM7)"));

    statusBar.setPortStatus(QStringLiteral("Disconnected (COM7)"), false);
    EXPECT_EQ(statusBar.portStatusText(), QStringLiteral("Disconnected (COM7)"));

    statusBar.setCounters(1024, 2048);
    EXPECT_TRUE(statusBar.counterText().contains(QStringLiteral("1024 B")));
    EXPECT_TRUE(statusBar.counterText().contains(QStringLiteral("2048 B")));
    EXPECT_TRUE(statusBar.counterText().contains(QStringLiteral("KB/s")));
    statusBar.setCounters(1, 1);
    EXPECT_TRUE(statusBar.counterText().contains(QStringLiteral("接收 1 B")));
    EXPECT_TRUE(statusBar.counterText().contains(QStringLiteral("发送 1 B")));
    EXPECT_FALSE(statusBar.counterText().contains(QStringLiteral("184467")));

    statusBar.setLogStatus(QStringLiteral("Logging paused"));
    EXPECT_EQ(statusBar.logStatusText(), QStringLiteral("Logging paused"));

    statusBar.showError(QStringLiteral("Open failed"));
    EXPECT_EQ(statusBar.currentMessage(), QStringLiteral("Open failed"));
}

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
