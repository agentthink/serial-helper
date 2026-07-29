#pragma once

#include <QTabWidget>

class StatusBar;

class TabManager : public QTabWidget
{
    Q_OBJECT

public:
    explicit TabManager(StatusBar *statusBar, QWidget *parent = nullptr);

public slots:
    void addSession();
    void closeSession(int index);
    void compactLargestSession();
    void detachSession(int index);
    void refreshCurrentSession();
    void saveCurrentSession();
    void showCurrentReceiveView();
    void showCurrentProtocolView();
    void showCurrentMacroView();
    void showCurrentAutoReplyView();
    void showCurrentWaveformView();

private:
    class SessionView *currentSession() const;

    StatusBar *m_statusBar = nullptr;
    int m_nextSessionNumber = 1;
};
