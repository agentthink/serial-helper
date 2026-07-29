#pragma once

#include <QMainWindow>

class StatusBar;
class TabManager;
class MemoryWatchdog;
class QMenu;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void setupMenus();
    void setupFileMenu();
    void setupSessionMenu();
    void setupSettingsMenu();
    void setupThemeActions(QMenu *settingsMenu);
    void setupDataMenus();
    void setupHelpMenu();
    void setupToolBar();
    void showUserManual();
    void showAboutDialog();

    StatusBar *m_statusBar = nullptr;
    TabManager *m_tabManager = nullptr;
    MemoryWatchdog *m_memoryWatchdog = nullptr;
};
