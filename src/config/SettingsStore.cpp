#include "config/SettingsStore.h"

#include "core/AppPaths.h"

#include <QCoreApplication>
#include <QDir>
#include <QSettings>

namespace Devi {

namespace {
QStringList defaultBlockedApps() {
    return {
        QStringLiteral("1password.exe"),
        QStringLiteral("bitwarden.exe"),
        QStringLiteral("keepass.exe"),
        QStringLiteral("keepassxc.exe"),
        QStringLiteral("lastpass.exe"),
        QStringLiteral("consent.exe"),
        QStringLiteral("InPrivate"),
        QStringLiteral("Incognito")
    };
}
} // namespace

SettingsStore::SettingsStore(const QString& filePath, QObject* parent)
    : QObject(parent)
    , m_filePath(filePath.isEmpty() ? AppPaths::settingsFilePath() : filePath) {
    m_blockedApps = defaultBlockedApps();
    load();
}

void SettingsStore::load() {
    QSettings s(m_filePath, QSettings::IniFormat);

    m_themeMode = static_cast<ThemeMode>(s.value(QStringLiteral("app/themeMode"), 0).toInt());
    m_launchOnStartup = s.value(QStringLiteral("app/launchOnStartup"), false).toBool();
    m_startMinimizedToTray = s.value(QStringLiteral("app/startMinimizedToTray"), false).toBool();
    m_onboardingCompleted = s.value(QStringLiteral("app/onboardingCompleted"), false).toBool();
    m_logLevel = s.value(QStringLiteral("app/logLevel"), 1).toInt();

    m_floatingBarPos = s.value(QStringLiteral("floating/position"), QPoint(-1, -1)).toPoint();
    m_floatingBarAutoHide = s.value(QStringLiteral("floating/autoHide"), false).toBool();
    m_floatingBarHotkey = s.value(QStringLiteral("floating/hotkey"), QStringLiteral("Ctrl+Alt+Space")).toString();

    m_voiceMode = static_cast<VoiceMode>(s.value(QStringLiteral("voice/mode"), 1).toInt());
    m_microphoneEndpointId = s.value(QStringLiteral("voice/micEndpointId")).toString();
    m_dictationHotkey = s.value(QStringLiteral("voice/dictationHotkey"), QStringLiteral("F8")).toString();
    m_commandHotkey = s.value(QStringLiteral("voice/commandHotkey"), QStringLiteral("F9")).toString();
    m_emergencyStopHotkey = s.value(QStringLiteral("voice/emergencyStopHotkey"), QStringLiteral("Ctrl+Alt+X")).toString();
    m_doubleTapHandsFree = s.value(QStringLiteral("voice/doubleTapHandsFree"), true).toBool();
    m_keystrokeFallback = s.value(QStringLiteral("voice/keystrokeFallback"), false).toBool();
    m_playAudioChimes = s.value(QStringLiteral("voice/playAudioChimes"), true).toBool();
    m_selectedModelId = s.value(QStringLiteral("voice/selectedModelId"), QStringLiteral("base-q8")).toString();
    m_speechLanguage = s.value(QStringLiteral("voice/speechLanguage"), QStringLiteral("auto")).toString();
    m_responseLanguage = s.value(QStringLiteral("voice/responseLanguage"), QStringLiteral("en")).toString();

    m_wakeWordEnabled = s.value(QStringLiteral("wake/enabled"), false).toBool();
    m_wakeWordPhrase = s.value(QStringLiteral("wake/phrase"), QStringLiteral("Hey Devi")).toString();
    m_wakeWordSensitivity = s.value(QStringLiteral("wake/sensitivity"), 0.72).toDouble();

    m_activeProviderId = s.value(QStringLiteral("ai/activeProviderId"), QStringLiteral("gemini")).toString();
    m_aiTimeoutSeconds = s.value(QStringLiteral("ai/timeoutSeconds"), 45).toInt();

    m_screenAwarenessEnabled = s.value(QStringLiteral("privacy/screenAwarenessEnabled"), true).toBool();
    m_cloudVisionAuthorized = s.value(QStringLiteral("privacy/cloudVisionAuthorized"), false).toBool();
    if (s.contains(QStringLiteral("privacy/blockedApps"))) {
        m_blockedApps = s.value(QStringLiteral("privacy/blockedApps")).toStringList();
    } else {
        m_blockedApps = defaultBlockedApps();
    }

    m_automationEnabled = s.value(QStringLiteral("automation/enabled"), true).toBool();
    m_approvalPolicy = static_cast<ApprovalPolicy>(s.value(QStringLiteral("automation/approvalPolicy"), 2).toInt());
    m_automationStepTimeoutMs = s.value(QStringLiteral("automation/stepTimeoutMs"), 10000).toInt();
}

void SettingsStore::save() {
    QSettings s(m_filePath, QSettings::IniFormat);

    s.setValue(QStringLiteral("app/themeMode"), static_cast<int>(m_themeMode));
    s.setValue(QStringLiteral("app/launchOnStartup"), m_launchOnStartup);
    s.setValue(QStringLiteral("app/startMinimizedToTray"), m_startMinimizedToTray);
    s.setValue(QStringLiteral("app/onboardingCompleted"), m_onboardingCompleted);
    s.setValue(QStringLiteral("app/logLevel"), m_logLevel);

    s.setValue(QStringLiteral("floating/position"), m_floatingBarPos);
    s.setValue(QStringLiteral("floating/autoHide"), m_floatingBarAutoHide);
    s.setValue(QStringLiteral("floating/hotkey"), m_floatingBarHotkey);

    s.setValue(QStringLiteral("voice/mode"), static_cast<int>(m_voiceMode));
    s.setValue(QStringLiteral("voice/micEndpointId"), m_microphoneEndpointId);
    s.setValue(QStringLiteral("voice/dictationHotkey"), m_dictationHotkey);
    s.setValue(QStringLiteral("voice/commandHotkey"), m_commandHotkey);
    s.setValue(QStringLiteral("voice/emergencyStopHotkey"), m_emergencyStopHotkey);
    s.setValue(QStringLiteral("voice/doubleTapHandsFree"), m_doubleTapHandsFree);
    s.setValue(QStringLiteral("voice/keystrokeFallback"), m_keystrokeFallback);
    s.setValue(QStringLiteral("voice/playAudioChimes"), m_playAudioChimes);
    s.setValue(QStringLiteral("voice/selectedModelId"), m_selectedModelId);
    s.setValue(QStringLiteral("voice/speechLanguage"), m_speechLanguage);
    s.setValue(QStringLiteral("voice/responseLanguage"), m_responseLanguage);

    s.setValue(QStringLiteral("wake/enabled"), m_wakeWordEnabled);
    s.setValue(QStringLiteral("wake/phrase"), m_wakeWordPhrase);
    s.setValue(QStringLiteral("wake/sensitivity"), m_wakeWordSensitivity);

    s.setValue(QStringLiteral("ai/activeProviderId"), m_activeProviderId);
    s.setValue(QStringLiteral("ai/timeoutSeconds"), m_aiTimeoutSeconds);

    s.setValue(QStringLiteral("privacy/screenAwarenessEnabled"), m_screenAwarenessEnabled);
    s.setValue(QStringLiteral("privacy/cloudVisionAuthorized"), m_cloudVisionAuthorized);
    s.setValue(QStringLiteral("privacy/blockedApps"), m_blockedApps);

    s.setValue(QStringLiteral("automation/enabled"), m_automationEnabled);
    s.setValue(QStringLiteral("automation/approvalPolicy"), static_cast<int>(m_approvalPolicy));
    s.setValue(QStringLiteral("automation/stepTimeoutMs"), m_automationStepTimeoutMs);
    s.sync();
}

void SettingsStore::setThemeMode(ThemeMode mode) {
    if (m_themeMode != mode) {
        m_themeMode = mode;
        save();
        emit themeModeChanged(mode);
        emit settingsChanged();
    }
}

void SettingsStore::setLaunchOnStartup(bool enabled) {
    if (m_launchOnStartup != enabled) {
        m_launchOnStartup = enabled;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setStartMinimizedToTray(bool enabled) {
    if (m_startMinimizedToTray != enabled) {
        m_startMinimizedToTray = enabled;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setOnboardingCompleted(bool completed) {
    if (m_onboardingCompleted != completed) {
        m_onboardingCompleted = completed;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setLogLevel(int level) {
    if (m_logLevel != level) {
        m_logLevel = level;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setFloatingBarPosition(const QPoint& pos) {
    if (m_floatingBarPos != pos) {
        m_floatingBarPos = pos;
        save();
    }
}

void SettingsStore::setFloatingBarAutoHide(bool enabled) {
    if (m_floatingBarAutoHide != enabled) {
        m_floatingBarAutoHide = enabled;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setFloatingBarHotkey(const QString& hotkey) {
    if (m_floatingBarHotkey != hotkey) {
        m_floatingBarHotkey = hotkey;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setVoiceMode(VoiceMode mode) {
    if (m_voiceMode != mode) {
        m_voiceMode = mode;
        save();
        emit voiceModeChanged(mode);
        emit settingsChanged();
    }
}

void SettingsStore::setMicrophoneEndpointId(const QString& id) {
    if (m_microphoneEndpointId != id) {
        m_microphoneEndpointId = id;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setDictationHotkey(const QString& hotkey) {
    if (m_dictationHotkey != hotkey) {
        m_dictationHotkey = hotkey;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setCommandHotkey(const QString& hotkey) {
    if (m_commandHotkey != hotkey) {
        m_commandHotkey = hotkey;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setEmergencyStopHotkey(const QString& hotkey) {
    if (m_emergencyStopHotkey != hotkey) {
        m_emergencyStopHotkey = hotkey;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setDoubleTapHandsFree(bool enabled) {
    if (m_doubleTapHandsFree != enabled) {
        m_doubleTapHandsFree = enabled;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setKeystrokeFallback(bool enabled) {
    if (m_keystrokeFallback != enabled) {
        m_keystrokeFallback = enabled;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setPlayAudioChimes(bool enabled) {
    if (m_playAudioChimes != enabled) {
        m_playAudioChimes = enabled;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setSelectedModelId(const QString& id) {
    if (m_selectedModelId != id) {
        m_selectedModelId = id;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setSpeechLanguage(const QString& lang) {
    if (m_speechLanguage != lang) {
        m_speechLanguage = lang;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setResponseLanguage(const QString& lang) {
    if (m_responseLanguage != lang) {
        m_responseLanguage = lang;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setWakeWordEnabled(bool enabled) {
    if (m_wakeWordEnabled != enabled) {
        m_wakeWordEnabled = enabled;
        save();
        emit wakeWordSettingsChanged();
        emit settingsChanged();
    }
}

void SettingsStore::setWakeWordPhrase(const QString& phrase) {
    if (m_wakeWordPhrase != phrase) {
        m_wakeWordPhrase = phrase;
        save();
        emit wakeWordSettingsChanged();
        emit settingsChanged();
    }
}

void SettingsStore::setWakeWordSensitivity(double val) {
    if (!qFuzzyCompare(m_wakeWordSensitivity, val)) {
        m_wakeWordSensitivity = val;
        save();
        emit wakeWordSettingsChanged();
        emit settingsChanged();
    }
}

void SettingsStore::setActiveProviderId(const QString& id) {
    if (m_activeProviderId != id) {
        m_activeProviderId = id;
        save();
        emit settingsChanged();
    }
}

QString SettingsStore::providerBaseUrl(const QString& providerId) const {
    QSettings s(m_filePath, QSettings::IniFormat);
    QString def;
    if (providerId == QLatin1String("openrouter")) {
        def = QStringLiteral("https://openrouter.ai/api/v1");
    } else if (providerId == QLatin1String("openai")) {
        def = QStringLiteral("https://api.openai.com/v1");
    } else if (providerId == QLatin1String("gemini")) {
        def = QStringLiteral("https://generativelanguage.googleapis.com/v1beta");
    } else if (providerId == QLatin1String("local")) {
        def = QStringLiteral("http://127.0.0.1:11434");
    }
    return s.value(QStringLiteral("providers/%1/baseUrl").arg(providerId), def).toString();
}

void SettingsStore::setProviderBaseUrl(const QString& providerId, const QString& url) {
    QSettings s(m_filePath, QSettings::IniFormat);
    s.setValue(QStringLiteral("providers/%1/baseUrl").arg(providerId), url);
    s.sync();
    emit settingsChanged();
}

QString SettingsStore::providerModel(const QString& providerId) const {
    QSettings s(m_filePath, QSettings::IniFormat);
    QString def;
    if (providerId == QLatin1String("openrouter")) {
        def = QStringLiteral("google/gemini-2.5-flash");
    } else if (providerId == QLatin1String("openai")) {
        def = QStringLiteral("gpt-4o-mini");
    } else if (providerId == QLatin1String("gemini")) {
        def = QStringLiteral("gemini-2.5-flash");
    } else if (providerId == QLatin1String("local")) {
        def = QStringLiteral("llama3.2");
    }
    return s.value(QStringLiteral("providers/%1/model").arg(providerId), def).toString();
}

void SettingsStore::setProviderModel(const QString& providerId, const QString& model) {
    QSettings s(m_filePath, QSettings::IniFormat);
    s.setValue(QStringLiteral("providers/%1/model").arg(providerId), model);
    s.sync();
    emit settingsChanged();
}

bool SettingsStore::providerVisionEnabled(const QString& providerId) const {
    QSettings s(m_filePath, QSettings::IniFormat);
    return s.value(QStringLiteral("providers/%1/vision").arg(providerId), providerId != QLatin1String("local")).toBool();
}

void SettingsStore::setProviderVisionEnabled(const QString& providerId, bool enabled) {
    QSettings s(m_filePath, QSettings::IniFormat);
    s.setValue(QStringLiteral("providers/%1/vision").arg(providerId), enabled);
    s.sync();
    emit settingsChanged();
}

bool SettingsStore::providerToolsEnabled(const QString& providerId) const {
    QSettings s(m_filePath, QSettings::IniFormat);
    return s.value(QStringLiteral("providers/%1/tools").arg(providerId), true).toBool();
}

void SettingsStore::setProviderToolsEnabled(const QString& providerId, bool enabled) {
    QSettings s(m_filePath, QSettings::IniFormat);
    s.setValue(QStringLiteral("providers/%1/tools").arg(providerId), enabled);
    s.sync();
    emit settingsChanged();
}

void SettingsStore::setAiTimeoutSeconds(int seconds) {
    if (m_aiTimeoutSeconds != seconds) {
        m_aiTimeoutSeconds = seconds;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setScreenAwarenessEnabled(bool enabled) {
    if (m_screenAwarenessEnabled != enabled) {
        m_screenAwarenessEnabled = enabled;
        save();
        emit screenAwarenessChanged(enabled);
        emit settingsChanged();
    }
}

void SettingsStore::setCloudVisionAuthorized(bool enabled) {
    if (m_cloudVisionAuthorized != enabled) {
        m_cloudVisionAuthorized = enabled;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setBlockedApps(const QStringList& apps) {
    if (m_blockedApps != apps) {
        m_blockedApps = apps;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setAutomationEnabled(bool enabled) {
    if (m_automationEnabled != enabled) {
        m_automationEnabled = enabled;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setApprovalPolicy(ApprovalPolicy policy) {
    if (m_approvalPolicy != policy) {
        m_approvalPolicy = policy;
        save();
        emit settingsChanged();
    }
}

void SettingsStore::setAutomationStepTimeoutMs(int ms) {
    if (m_automationStepTimeoutMs != ms) {
        m_automationStepTimeoutMs = ms;
        save();
        emit settingsChanged();
    }
}

bool SettingsStore::applyWindowsAutoStart(bool enabled, const QString& executablePath) {
#ifdef Q_OS_WIN
    QSettings runReg(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"),
                     QSettings::NativeFormat);
    if (enabled) {
        const QString exe = executablePath.isEmpty()
            ? QDir::toNativeSeparators(QCoreApplication::applicationFilePath())
            : QDir::toNativeSeparators(executablePath);
        runReg.setValue(QStringLiteral("Devi"), QStringLiteral("\"%1\" --minimized").arg(exe));
    } else {
        runReg.remove(QStringLiteral("Devi"));
    }
    runReg.sync();
    return runReg.status() == QSettings::NoError;
#else
    Q_UNUSED(enabled)
    Q_UNUSED(executablePath)
    return false;
#endif
}

} // namespace Devi
