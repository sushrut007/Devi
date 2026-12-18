#include "logging/DeviLogger.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutex>
#include <QMutexLocker>
#include <QRegularExpression>
#include <QTextStream>

Q_LOGGING_CATEGORY(lcDeviCore, "devi.core")
Q_LOGGING_CATEGORY(lcDeviSpeech, "devi.speech")
Q_LOGGING_CATEGORY(lcDeviWake, "devi.wake")
Q_LOGGING_CATEGORY(lcDeviAI, "devi.ai")
Q_LOGGING_CATEGORY(lcDeviScreen, "devi.screen")
Q_LOGGING_CATEGORY(lcDeviAuto, "devi.auto")
Q_LOGGING_CATEGORY(lcDeviAgent, "devi.agent")

namespace Devi {

namespace {
QMutex g_logMutex;
QFile* g_logFile = nullptr;
QString g_logPath;
DeviLogger::Level g_minLevel = DeviLogger::Level::Info;
constexpr qint64 kMaxLogBytes = 5 * 1024 * 1024;

DeviLogger::Level qtTypeToLevel(QtMsgType type) {
    switch (type) {
    case QtDebugMsg:
        return DeviLogger::Level::Debug;
    case QtInfoMsg:
        return DeviLogger::Level::Info;
    case QtWarningMsg:
        return DeviLogger::Level::Warning;
    case QtCriticalMsg:
    case QtFatalMsg:
        return DeviLogger::Level::Error;
    }
    return DeviLogger::Level::Info;
}

const char* levelLabel(QtMsgType type) {
    switch (type) {
    case QtDebugMsg:
        return "DEBUG";
    case QtInfoMsg:
        return "INFO";
    case QtWarningMsg:
        return "WARN";
    case QtCriticalMsg:
        return "ERROR";
    case QtFatalMsg:
        return "FATAL";
    }
    return "INFO";
}

void rotateIfNeededLocked() {
    if (!g_logFile || !g_logFile->isOpen()) {
        return;
    }
    if (g_logFile->size() < kMaxLogBytes) {
        return;
    }
    g_logFile->close();
    const QString backup = g_logPath + QStringLiteral(".1");
    QFile::remove(backup);
    QFile::rename(g_logPath, backup);
    g_logFile->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text);
}

void messageHandler(QtMsgType type, const QMessageLogContext& ctx, const QString& msg) {
    const DeviLogger::Level msgLvl = qtTypeToLevel(type);
    if (static_cast<int>(msgLvl) < static_cast<int>(g_minLevel)) {
        return;
    }

    const QString ts = QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs);
    const QString cat = ctx.category ? QString::fromUtf8(ctx.category) : QStringLiteral("default");
    const QString safeMsg = DeviLogger::redactSecrets(msg);
    const QString line = QStringLiteral("[%1] [%2] [%3] %4\n")
                             .arg(ts, QLatin1String(levelLabel(type)), cat, safeMsg);

    QMutexLocker lock(&g_logMutex);
    if (g_logFile && g_logFile->isOpen()) {
        rotateIfNeededLocked();
        QTextStream out(g_logFile);
        out << line;
        out.flush();
    }
#ifdef QT_DEBUG
    fprintf(stderr, "%s", line.toUtf8().constData());
#endif
}
} // namespace

void DeviLogger::initialize(const QString& logDirectory, Level minLevel) {
    QMutexLocker lock(&g_logMutex);
    g_minLevel = minLevel;
    QDir dir(logDirectory);
    if (!dir.exists()) {
        dir.mkpath(QStringLiteral("."));
    }
    g_logPath = dir.filePath(QStringLiteral("devi.log"));
    if (!g_logFile) {
        g_logFile = new QFile(g_logPath);
    } else {
        if (g_logFile->isOpen()) {
            g_logFile->close();
        }
        g_logFile->setFileName(g_logPath);
    }
    g_logFile->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text);
    qInstallMessageHandler(messageHandler);
}

void DeviLogger::shutdown() {
    qInstallMessageHandler(nullptr);
    QMutexLocker lock(&g_logMutex);
    if (g_logFile) {
        if (g_logFile->isOpen()) {
            g_logFile->flush();
            g_logFile->close();
        }
        delete g_logFile;
        g_logFile = nullptr;
    }
}

void DeviLogger::setMinLevel(Level level) {
    QMutexLocker lock(&g_logMutex);
    g_minLevel = level;
}

DeviLogger::Level DeviLogger::minLevel() {
    QMutexLocker lock(&g_logMutex);
    return g_minLevel;
}

QString DeviLogger::currentLogFilePath() {
    QMutexLocker lock(&g_logMutex);
    return g_logPath;
}

QString DeviLogger::redactSecrets(const QString& input) {
    QString out = input;
    static const QRegularExpression reBearer(
        QStringLiteral(R"((?i)(authorization\s*[:=]\s*bearer\s+|bearer\s+)[A-Za-z0-9._\-+/=]{8,})"));
    out.replace(reBearer, QStringLiteral("\\1[REDACTED]"));

    static const QRegularExpression reHeaderKey(
        QStringLiteral(R"((?i)(x-goog-api-key|api[_-]?key)\s*[:=]\s*([^\s,;\"']{6,}))"));
    out.replace(reHeaderKey, QStringLiteral("\\1=[REDACTED]"));

    static const QRegularExpression reOpenAIKey(
        QStringLiteral(R"(\bsk-(?:or-v1-|proj-)?[A-Za-z0-9_\-]{16,}\b)"));
    out.replace(reOpenAIKey, QStringLiteral("[REDACTED_KEY]"));

    static const QRegularExpression reGoogleKey(
        QStringLiteral(R"(\bAIza[0-9A-Za-z\-_]{20,}\b)"));
    out.replace(reGoogleKey, QStringLiteral("[REDACTED_KEY]"));

    return out;
}

} // namespace Devi
