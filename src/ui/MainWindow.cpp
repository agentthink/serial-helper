#include "MainWindow.h"

#include <QAction>
#include <QActionGroup>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QFile>
#include <QIcon>
#include <QMenuBar>
#include <QMessageBox>
#include <QToolBar>
#include <QUrl>

#include "app/Application.h"
#include "core/Configuration.h"
#include "core/MemoryWatchdog.h"
#include "ui/StatusBar.h"
#include "ui/TabManager.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("串口调试助手"));
    setWindowIcon(QIcon(QStringLiteral(":/icons/app.svg")));
    setMinimumSize(800, 600);

    m_statusBar = new StatusBar(this);
    setStatusBar(m_statusBar);

    m_tabManager = new TabManager(m_statusBar, this);
    setCentralWidget(m_tabManager);

    setupMenus();
    setupToolBar();

    m_memoryWatchdog = new MemoryWatchdog(this);
    connect(m_memoryWatchdog, &MemoryWatchdog::memoryUsageChanged, this, [this](quint64 bytes)
    {
        if (bytes > 0)
        {
            m_statusBar->setLogStatus(tr("内存 %1 MB").arg(bytes / 1024 / 1024));
        }
    });
    connect(m_memoryWatchdog, &MemoryWatchdog::memoryLimitExceeded, this, [this](quint64 bytes)
    {
        m_tabManager->compactLargestSession();
        m_statusBar->setLogStatus(tr("内存已压缩：%1 MB").arg(bytes / 1024 / 1024));
    });
    m_memoryWatchdog->start();

    setGeometry(Configuration::instance().windowGeometry());
    if (Configuration::instance().isWindowMaximized())
    {
        showMaximized();
    }
}

MainWindow::~MainWindow() = default;

void MainWindow::setupMenus()
{
    setupFileMenu();
    setupSessionMenu();
    setupSettingsMenu();
    setupDataMenus();
    setupHelpMenu();
}

void MainWindow::setupFileMenu()
{
    QMenu *fileMenu = menuBar()->addMenu(tr("文件"));
    fileMenu->addAction(tr("新建会话"), m_tabManager, &TabManager::addSession);
    fileMenu->addAction(tr("保存当前设置"), m_tabManager, &TabManager::saveCurrentSession);
    fileMenu->addSeparator();
    fileMenu->addAction(tr("退出"), this, &QWidget::close);
}

void MainWindow::setupSessionMenu()
{
    QMenu *sessionMenu = menuBar()->addMenu(tr("会话"));
    sessionMenu->addAction(tr("刷新串口列表"), m_tabManager, &TabManager::refreshCurrentSession);
    sessionMenu->addAction(tr("收发日志"), m_tabManager, &TabManager::showCurrentReceiveView);
    sessionMenu->addAction(tr("自动应答"), m_tabManager, &TabManager::showCurrentAutoReplyView);
    sessionMenu->addAction(tr("脚本自动化"), m_tabManager, &TabManager::showCurrentMacroView);
}

void MainWindow::setupSettingsMenu()
{
    QMenu *settingsMenu = menuBar()->addMenu(tr("设置"));
    settingsMenu->addAction(tr("保存当前串口设置"), m_tabManager, &TabManager::saveCurrentSession);
    settingsMenu->addAction(tr("压缩最大接收区"), m_tabManager, &TabManager::compactLargestSession);
    settingsMenu->addSeparator();
    setupThemeActions(settingsMenu);
}

void MainWindow::setupThemeActions(QMenu *settingsMenu)
{
    QActionGroup *themeGroup = new QActionGroup(settingsMenu);
    themeGroup->setExclusive(true);
    QAction *darkThemeAction = settingsMenu->addAction(tr("暗色主题"));
    QAction *lightThemeAction = settingsMenu->addAction(tr("亮色主题"));
    darkThemeAction->setCheckable(true);
    lightThemeAction->setCheckable(true);
    darkThemeAction->setActionGroup(themeGroup);
    lightThemeAction->setActionGroup(themeGroup);
    darkThemeAction->setObjectName(QStringLiteral("darkThemeAction"));
    lightThemeAction->setObjectName(QStringLiteral("lightThemeAction"));
    Application *application = static_cast<Application *>(qApp);
    darkThemeAction->setChecked(application->themeManager()->currentTheme() == ThemeManager::Theme::Dark);
    lightThemeAction->setChecked(application->themeManager()->currentTheme() == ThemeManager::Theme::Light);
    connect(darkThemeAction, &QAction::triggered, this, [application]()
    {
        application->themeManager()->applyTheme(ThemeManager::Theme::Dark);
        Configuration::instance().setThemeName(QStringLiteral("dark"));
    });
    connect(lightThemeAction, &QAction::triggered, this, [application]()
    {
        application->themeManager()->applyTheme(ThemeManager::Theme::Light);
        Configuration::instance().setThemeName(QStringLiteral("light"));
    });
}

void MainWindow::setupDataMenus()
{
    QMenu *visualMenu = menuBar()->addMenu(tr("数据可视化"));
    visualMenu->addAction(tr("实时波形"), m_tabManager, &TabManager::showCurrentWaveformView);

    QMenu *protocolMenu = menuBar()->addMenu(tr("协议"));
    protocolMenu->addAction(tr("协议解析"), m_tabManager, &TabManager::showCurrentProtocolView);

    QMenu *toolsMenu = menuBar()->addMenu(tr("工具"));
    toolsMenu->addAction(tr("刷新串口"), m_tabManager, &TabManager::refreshCurrentSession);
    toolsMenu->addAction(tr("自动应答"), m_tabManager, &TabManager::showCurrentAutoReplyView);
    toolsMenu->addAction(tr("清理接收区内存"), m_tabManager, &TabManager::compactLargestSession);
}

void MainWindow::setupHelpMenu()
{
    QMenu *helpMenu = menuBar()->addMenu(tr("帮助"));
    helpMenu->addAction(tr("用户手册"), this, &MainWindow::showUserManual);
    helpMenu->addAction(tr("关于"), this, &MainWindow::showAboutDialog);
}

void MainWindow::setupToolBar()
{
    auto *toolbar = addToolBar(tr("工具栏"));
    toolbar->setMovable(false);
    QAction *newSessionAction = toolbar->addAction(tr("新建会话"), m_tabManager, &TabManager::addSession);
    newSessionAction->setToolTip(tr("创建一个独立的串口会话"));
    QAction *refreshAction = toolbar->addAction(tr("刷新串口"), m_tabManager, &TabManager::refreshCurrentSession);
    refreshAction->setToolTip(tr("刷新当前会话的可用串口"));
    QAction *saveAction = toolbar->addAction(tr("保存设置"), m_tabManager, &TabManager::saveCurrentSession);
    saveAction->setToolTip(tr("保存当前串口设置"));
}

void MainWindow::showUserManual()
{
    const QString manualPath = QCoreApplication::applicationDirPath()
        + QStringLiteral("/docs/user-manual.md");
    if (QFile::exists(manualPath) && QDesktopServices::openUrl(QUrl::fromLocalFile(manualPath)))
    {
        return;
    }

    if (!QDesktopServices::openUrl(QUrl(QStringLiteral("https://github.com/haodehaode378/serial-port-assistant/blob/main/docs/user-manual.md"))))
    {
        QMessageBox::information(this, tr("用户手册"),
                                 tr("用户手册位于仓库 docs/user-manual.md。"));
    }
}

void MainWindow::showAboutDialog()
{
    QMessageBox::about(this, tr("关于"),
                       tr("Serial Port Assistant %1\n中文串口调试助手\nQt %2 / C++17\n\n%3")
                           .arg(QCoreApplication::applicationVersion(),
                                QString::fromUtf8(qVersion()),
                                QStringLiteral("https://github.com/haodehaode378/serial-port-assistant")));
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    Configuration::instance().setWindowMaximized(isMaximized());
    if (!isMaximized())
    {
        Configuration::instance().setWindowGeometry(geometry());
    }
    QMainWindow::closeEvent(event);
}
