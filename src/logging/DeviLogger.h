#pragma once

#include <QLoggingCategory>
#include <QString>

Q_DECLARE_LOGGING_CATEGORY(lcDeviCore)
Q_DECLARE_LOGGING_CATEGORY(lcDeviSpeech)
Q_DECLARE_LOGGING_CATEGORY(lcDeviWake)
Q_DECLARE_LOGGING_CATEGORY(lcDeviAI)
Q_DECLARE_LOGGING_CATEGORY(lcDeviScreen)
Q_DECLARE_LOGGING_CATEGORY(lcDeviAuto)
Q_DECLARE_LOGGING_CATEGORY(lcDeviAgent)

namespace Devi {

class DeviLogger {
public:
    enum class Level {
        Debug,
        Info,
        Warning,
        Error
    };

    static void initialize(const QString& logDirectory, Level minLevel = Level::Info);
    static void shutdown();
    static void setMinLevel(Level level);
    static Level minLevel();
    static QString currentLogFilePath();
    static QString redactSecrets(const QString& input);
};

} // namespace Devi
