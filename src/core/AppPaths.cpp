#include "core/AppPaths.h"

#include <QDir>
#include <QStandardPaths>

namespace Devi {

namespace {
QString resolveLocalAppDataSubdir(const QString& appFolder, const QString& sub) {
    QString base = qEnvironmentVariable("DEVI_DATA_DIR");
    if (base.isEmpty()) {
        const QString local = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
        base = QDir(local).filePath(appFolder);
    }
    return sub.isEmpty() ? base : QDir(base).filePath(sub);
}
} // namespace

QString AppPaths::dataRoot() {
    return resolveLocalAppDataSubdir(QStringLiteral("Devi"), QString());
}

QString AppPaths::modelsDir() {
    return resolveLocalAppDataSubdir(QStringLiteral("Devi"), QStringLiteral("models"));
}

QString AppPaths::vanniModelsDir() {
    const QString local = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    return QDir(local).filePath(QStringLiteral("Vaani/models"));
}

QString AppPaths::logsDir() {
    return resolveLocalAppDataSubdir(QStringLiteral("Devi"), QStringLiteral("logs"));
}

QString AppPaths::settingsFilePath() {
    return QDir(dataRoot()).filePath(QStringLiteral("settings.ini"));
}

QString AppPaths::databaseFilePath() {
    return QDir(dataRoot()).filePath(QStringLiteral("devi_history.sqlite"));
}

QString AppPaths::screenshotsDir() {
    return resolveLocalAppDataSubdir(QStringLiteral("Devi"), QStringLiteral("captures"));
}

void AppPaths::ensureDirectoriesExist() {
    for (const QString& path : {dataRoot(), modelsDir(), logsDir(), screenshotsDir()}) {
        QDir dir(path);
        if (!dir.exists()) {
            dir.mkpath(QStringLiteral("."));
        }
    }

    // Migrate models downloaded under legacy AppLocalDataLocation (e.g. %LOCALAPPDATA%/Devi/Devi/models)
    if (qEnvironmentVariableIsEmpty("DEVI_DATA_DIR")) {
        const QString appLocal = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
        const QString legacyModels = QDir(appLocal).filePath(QStringLiteral("models"));
        const QString targetModels = modelsDir();
        if (QDir(legacyModels).exists() &&
            QDir::cleanPath(legacyModels).compare(QDir::cleanPath(targetModels), Qt::CaseInsensitive) != 0) {
            QDir srcDir(legacyModels);
            for (const QFileInfo& sub : srcDir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot)) {
                const QString dstSub = QDir(targetModels).filePath(sub.fileName());
                QDir().mkpath(dstSub);
                for (const QFileInfo& f : QDir(sub.absoluteFilePath()).entryInfoList(QDir::Files)) {
                    const QString dstFile = QDir(dstSub).filePath(f.fileName());
                    if (!QFile::exists(dstFile)) {
                        QFile::rename(f.absoluteFilePath(), dstFile);
                    }
                }
            }
        }
    }
}

} // namespace Devi
