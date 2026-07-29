#include "app/Application.h"
#include "ui/MainWindow.h"
#include "ui/StatusBar.h"
#include "ui/TabManager.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QPushButton>
#include <QToolBar>

#include <gtest/gtest.h>

namespace
{
QString configPath()
{
    return QCoreApplication::applicationDirPath() + QStringLiteral("/ComAssistant.json");
}

QJsonObject readConfig()
{
    QFile file(configPath());
    EXPECT_TRUE(file.open(QIODevice::ReadOnly | QIODevice::Text));

    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    EXPECT_EQ(error.error, QJsonParseError::NoError);
    return document.object();
}
}

TEST(MainWindowTest, AppliesThemeBuildsShellAndPersistsWindowState)
{
    QFile::remove(configPath());

    auto *application = static_cast<Application *>(qApp);
    ASSERT_NE(application, nullptr);
    EXPECT_EQ(QCoreApplication::applicationName(), QStringLiteral("ComAssistant"));
    EXPECT_FALSE(QCoreApplication::applicationVersion().isEmpty());
    EXPECT_EQ(application->themeManager()->currentTheme(), ThemeManager::Theme::Dark);
    EXPECT_TRUE(application->styleSheet().contains(QStringLiteral("#1e1e2e")));

    MainWindow window;
    EXPECT_EQ(window.windowTitle(), QStringLiteral("串口调试助手"));
    EXPECT_FALSE(window.windowIcon().isNull());
    EXPECT_EQ(window.minimumSize(), QSize(800, 600));
    EXPECT_NE(qobject_cast<TabManager *>(window.centralWidget()), nullptr);
    EXPECT_NE(window.findChild<StatusBar *>(), nullptr);

    ASSERT_NE(window.menuBar(), nullptr);
    ASSERT_EQ(window.menuBar()->actions().size(), 7);
    for (QAction *action : window.menuBar()->actions())
    {
        EXPECT_FALSE(action->text().isEmpty());
    }
    bool hasAutoReplyAction = false;
    for (QAction *menuAction : window.menuBar()->actions())
    {
        const QMenu *menu = menuAction->menu();
        if (menu == nullptr)
        {
            continue;
        }
        for (QAction *action : menu->actions())
        {
            hasAutoReplyAction = hasAutoReplyAction || action->text() == QStringLiteral("自动应答");
        }
    }
    EXPECT_TRUE(hasAutoReplyAction);
    QAction *lightThemeAction = window.findChild<QAction *>(QStringLiteral("lightThemeAction"));
    ASSERT_NE(lightThemeAction, nullptr);
    lightThemeAction->trigger();
    EXPECT_EQ(application->themeManager()->currentTheme(), ThemeManager::Theme::Light);
    EXPECT_TRUE(application->styleSheet().contains(QStringLiteral("#f7f8fb")));
    EXPECT_EQ(readConfig().value(QStringLiteral("theme")).toString(), QStringLiteral("light"));

    const QList<QToolBar *> toolbars = window.findChildren<QToolBar *>();
    ASSERT_EQ(toolbars.size(), 1);
    const QList<QAction *> actions = toolbars.at(0)->actions();
    ASSERT_EQ(actions.size(), 3);
    EXPECT_EQ(actions.at(0)->text(), QStringLiteral("新建会话"));
    EXPECT_EQ(actions.at(1)->text(), QStringLiteral("刷新串口"));
    EXPECT_EQ(actions.at(2)->text(), QStringLiteral("保存设置"));
    for (QAction *action : actions)
    {
        EXPECT_FALSE(action->toolTip().isEmpty());
    }
    for (QPushButton *button : window.findChildren<QPushButton *>())
    {
        EXPECT_FALSE(button->toolTip().isEmpty());
    }
    QStringList labels;
    for (QLabel *label : window.findChildren<QLabel *>())
    {
        labels.append(label->text());
    }
    for (const QString &text : {QStringLiteral("端口"), QStringLiteral("波特率"), QStringLiteral("数据位"),
                                QStringLiteral("停止位"), QStringLiteral("校验"), QStringLiteral("流控")})
    {
        EXPECT_TRUE(labels.contains(text));
    }

    window.setGeometry(30, 40, 900, 700);
    window.show();
    ASSERT_TRUE(window.close());

    const QJsonObject root = readConfig();
    const QJsonObject savedWindow = root.value(QStringLiteral("window")).toObject();
    EXPECT_FALSE(savedWindow.value(QStringLiteral("maximized")).toBool());
    EXPECT_EQ(savedWindow.value(QStringLiteral("w")).toInt(), 900);
    EXPECT_EQ(savedWindow.value(QStringLiteral("h")).toInt(), 700);

    QFile::remove(configPath());
}

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    Application app(argc, argv);
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
