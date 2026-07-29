#include "TabManager.h"

#include <QMainWindow>
#include <QTabBar>

#include "ui/SessionView.h"
#include "ui/StatusBar.h"

TabManager::TabManager(StatusBar *statusBar, QWidget *parent)
    : QTabWidget(parent),
      m_statusBar(statusBar)
{
    setTabsClosable(true);
    setMovable(true);
    connect(this, &QTabWidget::tabCloseRequested, this, &TabManager::closeSession);
    connect(tabBar(), &QTabBar::tabBarDoubleClicked, this, &TabManager::detachSession);
    addSession();
}

void TabManager::addSession()
{
    auto *session = new SessionView(m_statusBar, this);
    const int index = addTab(session, tr("会话 %1").arg(m_nextSessionNumber++));
    setCurrentIndex(index);
}

void TabManager::closeSession(int index)
{
    if (count() <= 1)
    {
        return;
    }

    QWidget *page = widget(index);
    removeTab(index);
    page->deleteLater();
}

void TabManager::compactLargestSession()
{
    SessionView *largestSession = nullptr;
    int largestTextLength = -1;
    for (int i = 0; i < count(); ++i)
    {
        auto *session = qobject_cast<SessionView *>(widget(i));
        if (session == nullptr)
        {
            continue;
        }

        const int textLength = session->receiveTextLength();
        if (textLength > largestTextLength)
        {
            largestTextLength = textLength;
            largestSession = session;
        }
    }

    if (largestSession != nullptr)
    {
        largestSession->compactReceiveView();
    }
}

void TabManager::detachSession(int index)
{
    if (index < 0 || index >= count() || count() <= 1)
    {
        return;
    }

    QWidget *page = widget(index);
    const QString title = tabText(index);
    removeTab(index);

    auto *window = new QMainWindow();
    window->setAttribute(Qt::WA_DeleteOnClose);
    window->setWindowTitle(title);
    window->setMinimumSize(800, 600);
    window->setCentralWidget(page);
    window->show();
}

void TabManager::refreshCurrentSession()
{
    SessionView *session = currentSession();
    if (session != nullptr)
    {
        session->refreshPorts();
    }
}

void TabManager::saveCurrentSession()
{
    SessionView *session = currentSession();
    if (session != nullptr)
    {
        session->saveSettings();
    }
}

void TabManager::showCurrentReceiveView()
{
    SessionView *session = currentSession();
    if (session != nullptr)
    {
        session->showReceiveView();
    }
}

void TabManager::showCurrentProtocolView()
{
    SessionView *session = currentSession();
    if (session != nullptr)
    {
        session->showProtocolView();
    }
}

void TabManager::showCurrentMacroView()
{
    SessionView *session = currentSession();
    if (session != nullptr)
    {
        session->showMacroView();
    }
}

void TabManager::showCurrentAutoReplyView()
{
    SessionView *session = currentSession();
    if (session != nullptr)
    {
        session->showAutoReplyView();
    }
}

void TabManager::showCurrentWaveformView()
{
    SessionView *session = currentSession();
    if (session != nullptr)
    {
        session->showWaveformView();
    }
}

SessionView *TabManager::currentSession() const
{
    return qobject_cast<SessionView *>(currentWidget());
}
