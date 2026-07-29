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

#include <cassert>

namespace
{
QString configPath()
{
    return QCoreApplication::applicationDirPath() + QStringLiteral("/ComAssistant.json");
}

QJsonObject readConfig()
{
    QFile file(configPath());
    assert(file.open(QIODevice::ReadOnly | QIODevice::Text));

    QJsonParseError error;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);
    assert(error.error == QJsonParseError::NoError);
    return document.object();
}
}

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    Application app(argc, argv);
    QFile::remove(configPath());

    assert(QCoreApplication::applicationName() == QStringLiteral("ComAssistant"));
    assert(!QCoreApplication::applicationVersion().isEmpty());
    assert(app.themeManager()->currentTheme() == ThemeManager::Theme::Dark);
    assert(app.styleSheet().contains(QStringLiteral("#1e1e2e")));

    MainWindow window;
    assert(window.windowTitle() == QStringLiteral("串口调试助手"));
    assert(!window.windowIcon().isNull());
    assert(window.minimumSize().width() == 800);
    assert(window.minimumSize().height() == 600);
    assert(qobject_cast<TabManager *>(window.centralWidget()) != nullptr);
    assert(window.findChild<StatusBar *>() != nullptr);

    assert(window.menuBar() != nullptr);
    assert(window.menuBar()->actions().size() == 7);
    for (QAction *action : window.menuBar()->actions())
    {
        assert(!action->text().isEmpty());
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
    assert(hasAutoReplyAction);
    QAction *lightThemeAction = window.findChild<QAction *>(QStringLiteral("lightThemeAction"));
    assert(lightThemeAction != nullptr);
    lightThemeAction->trigger();
    assert(app.themeManager()->currentTheme() == ThemeManager::Theme::Light);
    assert(app.styleSheet().contains(QStringLiteral("#f7f8fb")));
    assert(readConfig().value(QStringLiteral("theme")).toString() == QStringLiteral("light"));

    const QList<QToolBar *> toolbars = window.findChildren<QToolBar *>();
    assert(toolbars.size() == 1);
    const QList<QAction *> actions = toolbars.at(0)->actions();
    assert(actions.size() == 3);
    assert(actions.at(0)->text() == QStringLiteral("新建会话"));
    assert(actions.at(1)->text() == QStringLiteral("刷新串口"));
    assert(actions.at(2)->text() == QStringLiteral("保存设置"));
    for (QAction *action : actions)
    {
        assert(!action->toolTip().isEmpty());
    }
    for (QPushButton *button : window.findChildren<QPushButton *>())
    {
        assert(!button->toolTip().isEmpty());
    }
    QStringList labels;
    for (QLabel *label : window.findChildren<QLabel *>())
    {
        labels.append(label->text());
    }
    assert(labels.contains(QStringLiteral("端口")));
    assert(labels.contains(QStringLiteral("波特率")));
    assert(labels.contains(QStringLiteral("数据位")));
    assert(labels.contains(QStringLiteral("停止位")));
    assert(labels.contains(QStringLiteral("校验")));
    assert(labels.contains(QStringLiteral("流控")));

    window.setGeometry(30, 40, 900, 700);
    window.show();
    assert(window.close());

    const QJsonObject root = readConfig();
    const QJsonObject savedWindow = root.value(QStringLiteral("window")).toObject();
    assert(!savedWindow.value(QStringLiteral("maximized")).toBool());
    assert(savedWindow.value(QStringLiteral("w")).toInt() == 900);
    assert(savedWindow.value(QStringLiteral("h")).toInt() == 700);

    QFile::remove(configPath());
    return 0;
}
