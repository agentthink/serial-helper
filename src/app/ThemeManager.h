#pragma once

#include <QObject>
#include <QString>

class QApplication;

class ThemeManager : public QObject
{
    Q_OBJECT

public:
    enum class Theme
    {
        Dark,
        Light
    };

    explicit ThemeManager(QApplication *application, QObject *parent = nullptr);

    void applyTheme(Theme theme);
    Theme currentTheme() const;

private:
    QApplication *m_application = nullptr;
    Theme m_currentTheme = Theme::Dark;
};

