#include "ui/StatusBar.h"

#include <QApplication>

#include <cassert>

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);

    StatusBar statusBar;
    assert(!statusBar.portStatusText().isEmpty());
    assert(statusBar.counterText().contains(QStringLiteral("0 B")));
    assert(!statusBar.logStatusText().isEmpty());

    statusBar.setPortStatus(QStringLiteral("Connected (COM7)"), true);
    assert(statusBar.portStatusText() == QStringLiteral("Connected (COM7)"));

    statusBar.setPortStatus(QStringLiteral("Disconnected (COM7)"), false);
    assert(statusBar.portStatusText() == QStringLiteral("Disconnected (COM7)"));

    statusBar.setCounters(1024, 2048);
    assert(statusBar.counterText().contains(QStringLiteral("1024 B")));
    assert(statusBar.counterText().contains(QStringLiteral("2048 B")));
    assert(statusBar.counterText().contains(QStringLiteral("KB/s")));
    statusBar.setCounters(1, 1);
    assert(statusBar.counterText().contains(QStringLiteral("接收 1 B")));
    assert(statusBar.counterText().contains(QStringLiteral("发送 1 B")));
    assert(!statusBar.counterText().contains(QStringLiteral("184467")));

    statusBar.setLogStatus(QStringLiteral("Logging paused"));
    assert(statusBar.logStatusText() == QStringLiteral("Logging paused"));

    statusBar.showError(QStringLiteral("Open failed"));
    assert(statusBar.currentMessage() == QStringLiteral("Open failed"));
    return 0;
}
