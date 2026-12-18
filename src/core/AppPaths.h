#pragma once

#include <QString>

namespace Devi {

class AppPaths {
public:
    static QString dataRoot();
    static QString modelsDir();
    static QString vanniModelsDir();
    static QString logsDir();
    static QString settingsFilePath();
    static QString databaseFilePath();
    static QString screenshotsDir();

    static void ensureDirectoriesExist();
};

} // namespace Devi
