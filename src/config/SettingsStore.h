#pragma once

#include <QObject>
#include <QPoint>
#include <QString>
#include <QStringList>

namespace Devi {

class SettingsStore : public QObject {
    Q_OBJECT
public:
    enum class ThemeMode {
        System,
        Light,
        Dark
    };
    Q_ENUM(ThemeMode)

    enum class VoiceMode {
        Dictation,
        AICommand
    };
    Q_ENUM(VoiceMode)

    enum class ApprovalPolicy {
        AskAll,
        AskMediumAndHigh,
        AskHighRiskOnly
    };
    Q_ENUM(ApprovalPolicy)

    explicit SettingsStore(const QString& filePath = QString(), QObject* parent = nullptr);

    void load();
    void save();

    // Appearance & App Preferences
    ThemeMode themeMode() const { return m_themeMode; }
    void setThemeMode(ThemeMode mode);

    bool launchOnStartup() const { return m_launchOnStartup; }
    void setLaunchOnStartup(bool enabled);

    bool startMinimizedToTray() const { return m_startMinimizedToTray; }
    void setStartMinimizedToTray(bool enabled);

    bool onboardingCompleted() const { return m_onboardingCompleted; }
    void setOnboardingCompleted(bool completed);

    int logLevel() const { return m_logLevel; }
    void setLogLevel(int level);

    // Floating Bar
    QPoint floatingBarPosition() const { return m_floatingBarPos; }
    void setFloatingBarPosition(const QPoint& pos);

    bool floatingBarAutoHide() const { return m_floatingBarAutoHide; }
    void setFloatingBarAutoHide(bool enabled);

    QString floatingBarHotkey() const { return m_floatingBarHotkey; }
    void setFloatingBarHotkey(const QString& hotkey);

    // Voice & Speech (Vanni)
    VoiceMode voiceMode() const { return m_voiceMode; }
    void setVoiceMode(VoiceMode mode);

    QString microphoneEndpointId() const { return m_microphoneEndpointId; }
    void setMicrophoneEndpointId(const QString& id);

    QString dictationHotkey() const { return m_dictationHotkey; }
    void setDictationHotkey(const QString& hotkey);

    QString commandHotkey() const { return m_commandHotkey; }
    void setCommandHotkey(const QString& hotkey);

    QString emergencyStopHotkey() const { return m_emergencyStopHotkey; }
    void setEmergencyStopHotkey(const QString& hotkey);

    bool doubleTapHandsFree() const { return m_doubleTapHandsFree; }
    void setDoubleTapHandsFree(bool enabled);

    bool keystrokeFallback() const { return m_keystrokeFallback; }
    void setKeystrokeFallback(bool enabled);

    bool playAudioChimes() const { return m_playAudioChimes; }
    void setPlayAudioChimes(bool enabled);

    QString selectedModelId() const { return m_selectedModelId; }
    void setSelectedModelId(const QString& id);

    QString speechLanguage() const { return m_speechLanguage; }
    void setSpeechLanguage(const QString& lang);

    QString responseLanguage() const { return m_responseLanguage; }
    void setResponseLanguage(const QString& lang);

    // Wake Word
    bool wakeWordEnabled() const { return m_wakeWordEnabled; }
    void setWakeWordEnabled(bool enabled);

    QString wakeWordPhrase() const { return m_wakeWordPhrase; }
    void setWakeWordPhrase(const QString& phrase);

    double wakeWordSensitivity() const { return m_wakeWordSensitivity; }
    void setWakeWordSensitivity(double val);

    // AI Providers
    QString activeProviderId() const { return m_activeProviderId; }
    void setActiveProviderId(const QString& id);

    QString providerBaseUrl(const QString& providerId) const;
    void setProviderBaseUrl(const QString& providerId, const QString& url);

    QString providerModel(const QString& providerId) const;
    void setProviderModel(const QString& providerId, const QString& model);

    bool providerVisionEnabled(const QString& providerId) const;
    void setProviderVisionEnabled(const QString& providerId, bool enabled);

    bool providerToolsEnabled(const QString& providerId) const;
    void setProviderToolsEnabled(const QString& providerId, bool enabled);

    int aiTimeoutSeconds() const { return m_aiTimeoutSeconds; }
    void setAiTimeoutSeconds(int seconds);

    // Privacy & Automation
    bool screenAwarenessEnabled() const { return m_screenAwarenessEnabled; }
    void setScreenAwarenessEnabled(bool enabled);

    bool cloudVisionAuthorized() const { return m_cloudVisionAuthorized; }
    void setCloudVisionAuthorized(bool enabled);

    QStringList blockedApps() const { return m_blockedApps; }
    void setBlockedApps(const QStringList& apps);

    bool automationEnabled() const { return m_automationEnabled; }
    void setAutomationEnabled(bool enabled);

    ApprovalPolicy approvalPolicy() const { return m_approvalPolicy; }
    void setApprovalPolicy(ApprovalPolicy policy);

    int automationStepTimeoutMs() const { return m_automationStepTimeoutMs; }
    void setAutomationStepTimeoutMs(int ms);

    static bool applyWindowsAutoStart(bool enabled, const QString& executablePath = QString());

signals:
    void settingsChanged();
    void themeModeChanged(ThemeMode mode);
    void voiceModeChanged(VoiceMode mode);
    void screenAwarenessChanged(bool enabled);
    void wakeWordSettingsChanged();

private:
    QString m_filePath;
    ThemeMode m_themeMode = ThemeMode::System;
    bool m_launchOnStartup = false;
    bool m_startMinimizedToTray = false;
    bool m_onboardingCompleted = false;
    int m_logLevel = 1;

    QPoint m_floatingBarPos{-1, -1};
    bool m_floatingBarAutoHide = false;
    QString m_floatingBarHotkey = QStringLiteral("Ctrl+Alt+Space");

    VoiceMode m_voiceMode = VoiceMode::AICommand;
    QString m_microphoneEndpointId;
    QString m_dictationHotkey = QStringLiteral("F8");
    QString m_commandHotkey = QStringLiteral("F9");
    QString m_emergencyStopHotkey = QStringLiteral("Ctrl+Alt+X");
    bool m_doubleTapHandsFree = true;
    bool m_keystrokeFallback = false;
    bool m_playAudioChimes = true;
    QString m_selectedModelId = QStringLiteral("base-q8");
    QString m_speechLanguage = QStringLiteral("auto");
    QString m_responseLanguage = QStringLiteral("en");

    bool m_wakeWordEnabled = false;
    QString m_wakeWordPhrase = QStringLiteral("Hey Devi");
    double m_wakeWordSensitivity = 0.72;

    QString m_activeProviderId = QStringLiteral("gemini");
    int m_aiTimeoutSeconds = 45;

    bool m_screenAwarenessEnabled = true;
    bool m_cloudVisionAuthorized = false;
    QStringList m_blockedApps;
    bool m_automationEnabled = true;
    ApprovalPolicy m_approvalPolicy = ApprovalPolicy::AskHighRiskOnly;
    int m_automationStepTimeoutMs = 10000;
};

} // namespace Devi
