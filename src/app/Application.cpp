#include "Application.h"

#include "core/Configuration.h"

Application::Application(int &argc, char **argv)
    : QApplication(argc, argv),
      m_themeManager(this)
{
    setApplicationName(QStringLiteral("ComAssistant"));
    setApplicationVersion(QStringLiteral(PROJECT_VERSION));
    setOrganizationName(QStringLiteral("ComAssistant"));
    const ThemeManager::Theme theme = Configuration::instance().themeName() == QStringLiteral("light")
        ? ThemeManager::Theme::Light : ThemeManager::Theme::Dark;
    m_themeManager.applyTheme(theme);
}

ThemeManager *Application::themeManager()
{
    return &m_themeManager;
}
