#include "ThemeManager.h"

#include <QApplication>
#include <QFile>

ThemeManager::ThemeManager(QApplication *application, QObject *parent)
    : QObject(parent),
      m_application(application)
{
}

void ThemeManager::applyTheme(Theme theme)
{
    const QString path = theme == Theme::Dark
        ? QStringLiteral(":/theme/dark.qss")
        : QStringLiteral(":/theme/light.qss");

    QFile file(path);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        m_application->setStyleSheet(QString::fromUtf8(file.readAll()));
        m_currentTheme = theme;
    }
}

ThemeManager::Theme ThemeManager::currentTheme() const
{
    return m_currentTheme;
}

