#pragma once

#include <QApplication>

#include "app/ThemeManager.h"

class Application : public QApplication
{
public:
    Application(int &argc, char **argv);

    ThemeManager *themeManager();

private:
    ThemeManager m_themeManager;
};

