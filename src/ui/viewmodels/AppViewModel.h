#pragma once

#include "config/SettingsStore.h"
#include "security/CredentialStore.h"
#include "storage/HistoryStore.h"

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

namespace Devi {

class AppViewModel : public QObject {
    Q_OBJECT

    // Navigation & overlays
    Q_PROPERTY(QString currentPage READ currentPage WRITE setCurrentPage NOTIFY currentPageChanged)
    Q_PROPERTY(QString editingProviderId READ editingProviderId WRITE setEditingProviderId NOTIFY editingProviderIdChanged)
    Q_PROPERTY(bool showWizard READ showWizard WRITE setShowWizard NOTIFY showWizardChanged)
    Q_PROPERTY(bool floatingVisible READ floatingVisible WRITE setFloatingVisible NOTIFY floatingVisibleChanged)
    Q_PROPERTY(bool voiceSessionActive READ voiceSessionActive NOTIFY voiceSessionChanged)
    Q_PROPERTY(bool approvalPending READ approvalPending NOTIFY approvalChanged)

    // Readiness & status
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(QString speechEngineStatus READ speechEngineStatus NOTIFY statusChanged)
    Q_PROPERTY(bool speechReady READ speechReady NOTIFY statusChanged)
    Q_PROPERTY(QString activeProviderId READ activeProviderId WRITE setActiveProviderId NOTIFY settingsChanged)
    Q_PROPERTY(QString activeProviderName READ activeProviderName NOTIFY settingsChanged)
    Q_PROPERTY(QString connectionStatus READ connectionStatus NOTIFY statusChanged)
    Q_PROPERTY(QString wakeWordStatus READ wakeWordStatus NOTIFY statusChanged)
    Q_PROPERTY(bool screenAccessPaused READ screenAccessPaused WRITE setScreenAccessPaused NOTIFY settingsChanged)
    Q_PROPERTY(double micLevel READ micLevel NOTIFY micLevelChanged)
    Q_PROPERTY(bool vadSpeechDetected READ vadSpeechDetected NOTIFY voiceSessionChanged)
    Q_PROPERTY(QString voiceSessionPhase READ voiceSessionPhase NOTIFY voiceSessionChanged)
    Q_PROPERTY(QString liveTranscript READ liveTranscript NOTIFY voiceSessionChanged)
    Q_PROPERTY(QString assistantReply READ assistantReply NOTIFY assistantReplyChanged)
    Q_PROPERTY(QString automationStatus READ automationStatus NOTIFY assistantReplyChanged)
    Q_PROPERTY(bool isBusy READ isBusy NOTIFY voiceSessionChanged)
    Q_PROPERTY(QString hotkeyConflictWarning READ hotkeyConflictWarning NOTIFY settingsChanged)
    Q_PROPERTY(QPoint floatingPosition READ floatingPosition WRITE setFloatingPosition NOTIFY settingsChanged)
    Q_PROPERTY(bool quitting READ quitting NOTIFY quittingChanged)

    // Settings properties
    Q_PROPERTY(int voiceMode READ voiceMode WRITE setVoiceMode NOTIFY settingsChanged)
    Q_PROPERTY(QString microphoneEndpointId READ microphoneEndpointId WRITE setMicrophoneEndpointId NOTIFY settingsChanged)
    Q_PROPERTY(QStringList microphones READ microphones NOTIFY microphonesChanged)
    Q_PROPERTY(QString dictationHotkey READ dictationHotkey WRITE setDictationHotkey NOTIFY settingsChanged)
    Q_PROPERTY(QString commandHotkey READ commandHotkey WRITE setCommandHotkey NOTIFY settingsChanged)
    Q_PROPERTY(QString floatingBarHotkey READ floatingBarHotkey WRITE setFloatingBarHotkey NOTIFY settingsChanged)
    Q_PROPERTY(QString emergencyStopHotkey READ emergencyStopHotkey WRITE setEmergencyStopHotkey NOTIFY settingsChanged)
    Q_PROPERTY(bool doubleTapHandsFree READ doubleTapHandsFree WRITE setDoubleTapHandsFree NOTIFY settingsChanged)
    Q_PROPERTY(bool keystrokeFallback READ keystrokeFallback WRITE setKeystrokeFallback NOTIFY settingsChanged)
    Q_PROPERTY(bool playAudioChimes READ playAudioChimes WRITE setPlayAudioChimes NOTIFY settingsChanged)
    Q_PROPERTY(bool wakeWordEnabled READ wakeWordEnabled WRITE setWakeWordEnabled NOTIFY settingsChanged)
    Q_PROPERTY(QString wakeWordPhrase READ wakeWordPhrase WRITE setWakeWordPhrase NOTIFY settingsChanged)
    Q_PROPERTY(double wakeWordSensitivity READ wakeWordSensitivity WRITE setWakeWordSensitivity NOTIFY settingsChanged)

    Q_PROPERTY(bool screenAwarenessEnabled READ screenAwarenessEnabled WRITE setScreenAwarenessEnabled NOTIFY settingsChanged)
    Q_PROPERTY(bool cloudVisionAuthorized READ cloudVisionAuthorized WRITE setCloudVisionAuthorized NOTIFY settingsChanged)
    Q_PROPERTY(QStringList blockedApps READ blockedApps NOTIFY settingsChanged)
    Q_PROPERTY(bool automationEnabled READ automationEnabled WRITE setAutomationEnabled NOTIFY settingsChanged)
    Q_PROPERTY(int approvalPolicy READ approvalPolicy WRITE setApprovalPolicy NOTIFY settingsChanged)
    Q_PROPERTY(int automationStepTimeoutMs READ automationStepTimeoutMs WRITE setAutomationStepTimeoutMs NOTIFY settingsChanged)

    Q_PROPERTY(QString speechLanguage READ speechLanguage WRITE setSpeechLanguage NOTIFY settingsChanged)
    Q_PROPERTY(QString responseLanguage READ responseLanguage WRITE setResponseLanguage NOTIFY settingsChanged)
    Q_PROPERTY(QString selectedModelId READ selectedModelId WRITE setSelectedModelId NOTIFY modelsChanged)

    Q_PROPERTY(bool launchOnStartup READ launchOnStartup WRITE setLaunchOnStartup NOTIFY settingsChanged)
    Q_PROPERTY(bool startMinimizedToTray READ startMinimizedToTray WRITE setStartMinimizedToTray NOTIFY settingsChanged)
    Q_PROPERTY(bool floatingBarAutoHide READ floatingBarAutoHide WRITE setFloatingBarAutoHide NOTIFY settingsChanged)
    Q_PROPERTY(int logLevel READ logLevel WRITE setLogLevel NOTIFY settingsChanged)
    Q_PROPERTY(int aiTimeoutSeconds READ aiTimeoutSeconds WRITE setAiTimeoutSeconds NOTIFY settingsChanged)

    // Lists & models
    Q_PROPERTY(QVariantList providerCards READ providerCards NOTIFY settingsChanged)
    Q_PROPERTY(QVariantList speechModels READ speechModels NOTIFY modelsChanged)
    Q_PROPERTY(bool vanniModelsAvailable READ vanniModelsAvailable NOTIFY modelsChanged)
    Q_PROPERTY(bool modelDownloading READ modelDownloading NOTIFY modelsChanged)
    Q_PROPERTY(double modelDownloadProgress READ modelDownloadProgress NOTIFY modelsChanged)
    Q_PROPERTY(QString modelDownloadStatus READ modelDownloadStatus NOTIFY modelsChanged)
    Q_PROPERTY(QString modelsDirectory READ modelsDirectory CONSTANT)

    Q_PROPERTY(QVariantList historyItems READ historyItems NOTIFY historyChanged)
    Q_PROPERTY(QString historyFilter READ historyFilter WRITE setHistoryFilter NOTIFY historyChanged)
    Q_PROPERTY(QString historySearch READ historySearch WRITE setHistorySearch NOTIFY historyChanged)

    // Approval payload
    Q_PROPERTY(QString approvalTitle READ approvalTitle NOTIFY approvalChanged)
    Q_PROPERTY(QString approvalActionType READ approvalActionType NOTIFY approvalChanged)
    Q_PROPERTY(QString approvalTarget READ approvalTarget NOTIFY approvalChanged)
    Q_PROPERTY(QString approvalParams READ approvalParams NOTIFY approvalChanged)
    Q_PROPERTY(QString approvalRisk READ approvalRisk NOTIFY approvalChanged)

    // Toast notification
    Q_PROPERTY(QString toastMessage READ toastMessage NOTIFY toastChanged)
    Q_PROPERTY(bool toastIsError READ toastIsError NOTIFY toastChanged)

    // Test connection feedback
    Q_PROPERTY(bool testingConnection READ testingConnection NOTIFY connectionTestChanged)
    Q_PROPERTY(QString connectionTestResult READ connectionTestResult NOTIFY connectionTestChanged)
    Q_PROPERTY(bool connectionTestOk READ connectionTestOk NOTIFY connectionTestChanged)

public:
    AppViewModel(SettingsStore* settings, HistoryStore* history, CredentialStore* credentials,
                 QObject* parent = nullptr);

    QString currentPage() const { return m_currentPage; }
    void setCurrentPage(const QString& page);

    QString editingProviderId() const { return m_editingProviderId; }
    void setEditingProviderId(const QString& id);

    bool showWizard() const { return m_showWizard; }
    void setShowWizard(bool show);

    bool floatingVisible() const { return m_floatingVisible; }
    void setFloatingVisible(bool visible);

    bool voiceSessionActive() const { return m_voiceSessionActive; }
    bool approvalPending() const { return m_approvalPending; }

    QString appVersion() const;
    QString speechEngineStatus() const { return m_speechEngineStatus; }
    bool speechReady() const { return m_speechReady; }
    QString activeProviderId() const { return m_settings->activeProviderId(); }
    void setActiveProviderId(const QString& id);
    QString activeProviderName() const;
    QString connectionStatus() const { return m_connectionStatus; }
    QString wakeWordStatus() const { return m_wakeWordStatus; }
    bool screenAccessPaused() const { return m_screenAccessPaused; }
    void setScreenAccessPaused(bool paused);
    double micLevel() const { return m_micLevel; }
    bool vadSpeechDetected() const { return m_vadSpeechDetected; }
    QString voiceSessionPhase() const { return m_voiceSessionPhase; }
    QString liveTranscript() const { return m_liveTranscript; }
    QString assistantReply() const { return m_assistantReply; }
    QString automationStatus() const { return m_automationStatus; }
    bool isBusy() const { return m_isBusy; }
    QString hotkeyConflictWarning() const { return m_hotkeyConflictWarning; }
    QPoint floatingPosition() const { return m_settings->floatingBarPosition(); }
    void setFloatingPosition(const QPoint& pos);
    bool quitting() const { return m_quitting; }
    void markQuitting();
    void setOsHotkeyConflicts(const QStringList& conflicts);

    int voiceMode() const { return static_cast<int>(m_settings->voiceMode()); }
    void setVoiceMode(int mode);
    QString microphoneEndpointId() const { return m_settings->microphoneEndpointId(); }
    void setMicrophoneEndpointId(const QString& id);
    QStringList microphones() const { return m_microphones; }
    QString dictationHotkey() const { return m_settings->dictationHotkey(); }
    void setDictationHotkey(const QString& hk);
    QString commandHotkey() const { return m_settings->commandHotkey(); }
    void setCommandHotkey(const QString& hk);
    QString floatingBarHotkey() const { return m_settings->floatingBarHotkey(); }
    void setFloatingBarHotkey(const QString& hk);
    QString emergencyStopHotkey() const { return m_settings->emergencyStopHotkey(); }
    void setEmergencyStopHotkey(const QString& hk);
    bool doubleTapHandsFree() const { return m_settings->doubleTapHandsFree(); }
    void setDoubleTapHandsFree(bool enabled);
    bool keystrokeFallback() const { return m_settings->keystrokeFallback(); }
    void setKeystrokeFallback(bool enabled);
    bool playAudioChimes() const { return m_settings->playAudioChimes(); }
    void setPlayAudioChimes(bool enabled);
    bool wakeWordEnabled() const { return m_settings->wakeWordEnabled(); }
    void setWakeWordEnabled(bool enabled);
    QString wakeWordPhrase() const { return m_settings->wakeWordPhrase(); }
    void setWakeWordPhrase(const QString& phrase);
    double wakeWordSensitivity() const { return m_settings->wakeWordSensitivity(); }
    void setWakeWordSensitivity(double val);

    bool screenAwarenessEnabled() const { return m_settings->screenAwarenessEnabled(); }
    void setScreenAwarenessEnabled(bool enabled);
    bool cloudVisionAuthorized() const { return m_settings->cloudVisionAuthorized(); }
    void setCloudVisionAuthorized(bool enabled);
    QStringList blockedApps() const { return m_settings->blockedApps(); }
    bool automationEnabled() const { return m_settings->automationEnabled(); }
    void setAutomationEnabled(bool enabled);
    int approvalPolicy() const { return static_cast<int>(m_settings->approvalPolicy()); }
    void setApprovalPolicy(int policy);
    int automationStepTimeoutMs() const { return m_settings->automationStepTimeoutMs(); }
    void setAutomationStepTimeoutMs(int ms);

    QString speechLanguage() const { return m_settings->speechLanguage(); }
    void setSpeechLanguage(const QString& lang);
    QString responseLanguage() const { return m_settings->responseLanguage(); }
    void setResponseLanguage(const QString& lang);
    QString selectedModelId() const { return m_settings->selectedModelId(); }
    void setSelectedModelId(const QString& id);

    bool launchOnStartup() const { return m_settings->launchOnStartup(); }
    void setLaunchOnStartup(bool enabled);
    bool startMinimizedToTray() const { return m_settings->startMinimizedToTray(); }
    void setStartMinimizedToTray(bool enabled);
    bool floatingBarAutoHide() const { return m_settings->floatingBarAutoHide(); }
    void setFloatingBarAutoHide(bool enabled);
    int logLevel() const { return m_settings->logLevel(); }
    void setLogLevel(int level);
    int aiTimeoutSeconds() const { return m_settings->aiTimeoutSeconds(); }
    void setAiTimeoutSeconds(int seconds);

    QVariantList providerCards() const;
    QVariantList speechModels() const { return m_speechModels; }
    bool vanniModelsAvailable() const;
    bool modelDownloading() const { return m_modelDownloading; }
    double modelDownloadProgress() const { return m_modelDownloadProgress; }
    QString modelDownloadStatus() const { return m_modelDownloadStatus; }
    QString modelsDirectory() const;

    QVariantList historyItems() const { return m_historyItems; }
    QString historyFilter() const { return m_historyFilter; }
    void setHistoryFilter(const QString& filter);
    QString historySearch() const { return m_historySearch; }
    void setHistorySearch(const QString& search);

    QString approvalTitle() const { return m_approvalTitle; }
    QString approvalActionType() const { return m_approvalActionType; }
    QString approvalTarget() const { return m_approvalTarget; }
    QString approvalParams() const { return m_approvalParams; }
    QString approvalRisk() const { return m_approvalRisk; }

    QString toastMessage() const { return m_toastMessage; }
    bool toastIsError() const { return m_toastIsError; }

    bool testingConnection() const { return m_testingConnection; }
    QString connectionTestResult() const { return m_connectionTestResult; }
    bool connectionTestOk() const { return m_connectionTestOk; }

    // QML Invokable Actions
    Q_INVOKABLE void openProviderConfig(const QString& providerId);
    Q_INVOKABLE QVariantMap getProviderConfig(const QString& providerId) const;
    Q_INVOKABLE void saveProviderConfig(const QString& providerId, const QString& baseUrl,
                                          const QString& model, bool vision, bool tools,
                                          const QString& apiKey);
    Q_INVOKABLE void clearProviderApiKey(const QString& providerId);
    Q_INVOKABLE void testProviderConnection(const QString& providerId);

    Q_INVOKABLE void addBlockedApp(const QString& appName);
    Q_INVOKABLE void removeBlockedApp(const QString& appName);

    Q_INVOKABLE void submitTextCommand(const QString& text);
    Q_INVOKABLE void toggleVoiceCapture();
    Q_INVOKABLE void stopCurrentOperation();
    Q_INVOKABLE void copyToClipboard(const QString& text);

    Q_INVOKABLE void refreshMicrophones();
    Q_INVOKABLE void refreshModels();
    Q_INVOKABLE void importModelsFromVanni();
    Q_INVOKABLE void downloadModel(const QString& modelId);
    Q_INVOKABLE void cancelModelDownload();
    Q_INVOKABLE void deleteModel(const QString& modelId);

    Q_INVOKABLE void refreshHistory();
    Q_INVOKABLE void deleteHistoryItem(qint64 id);
    Q_INVOKABLE void clearHistory();
    Q_INVOKABLE void wipeAllCredentials();

    Q_INVOKABLE void finishWizard();
    Q_INVOKABLE void openLogsFolder();
    Q_INVOKABLE void openWindowsMicPrivacy();
    Q_INVOKABLE QString exportDiagnosticSummary() const;
    Q_INVOKABLE void approvePendingAction();
    Q_INVOKABLE void denyPendingAction();
    Q_INVOKABLE void showToast(const QString& message, bool isError = false);

    // Backend setters invoked by Phases 7-13 services
    void setSpeechState(bool ready, const QString& statusText);
    void setWakeWordState(const QString& statusText);
    void setMicLevel(double level);
    void setVoiceSessionState(bool active, const QString& phase, bool vadDetected,
                              const QString& transcript, bool busy);
    void setAssistantResponse(const QString& reply, const QString& autoStatus);
    void setMicrophones(const QStringList& mics);
    void setSpeechModels(const QVariantList& models);
    void setModelDownloadState(bool downloading, double progress, const QString& statusText);
    void setConnectionTestFeedback(bool testing, bool ok, const QString& message);
    void setPendingApproval(bool pending, const QString& title = QString(),
                            const QString& actionType = QString(), const QString& target = QString(),
                            const QString& params = QString(), const QString& risk = QString());

signals:
    void currentPageChanged();
    void editingProviderIdChanged();
    void showWizardChanged();
    void floatingVisibleChanged();
    void voiceSessionChanged();
    void approvalChanged();
    void statusChanged();
    void settingsChanged();
    void micLevelChanged();
    void assistantReplyChanged();
    void microphonesChanged();
    void modelsChanged();
    void historyChanged();
    void toastChanged();
    void connectionTestChanged();
    void quittingChanged();

    // Outbound service requests (connected in Phases 7-13)
    void textCommandSubmitted(const QString& text);
    void voiceCaptureToggleRequested();
    void emergencyStopRequested();
    void testProviderRequested(const QString& providerId);
    void downloadModelRequested(const QString& modelId);
    void cancelModelDownloadRequested();
    void deleteModelRequested(const QString& modelId);
    void refreshMicrophonesRequested();
    void approvalDecisionMade(bool approved);

private:
    void updateHotkeyConflicts();

    SettingsStore* m_settings = nullptr;
    HistoryStore* m_history = nullptr;
    CredentialStore* m_credentials = nullptr;

    QString m_currentPage = QStringLiteral("dashboard");
    QString m_editingProviderId = QStringLiteral("gemini");
    bool m_showWizard = false;
    bool m_floatingVisible = false;
    bool m_voiceSessionActive = false;
    bool m_approvalPending = false;

    QString m_speechEngineStatus = QStringLiteral("Checking speech models...");
    bool m_speechReady = false;
    QString m_connectionStatus = QStringLiteral("Not configured");
    QString m_wakeWordStatus = QStringLiteral("Off");
    bool m_screenAccessPaused = false;
    double m_micLevel = 0.0;
    bool m_vadSpeechDetected = false;
    QString m_voiceSessionPhase = QStringLiteral("Idle");
    QString m_liveTranscript;
    QString m_assistantReply;
    QString m_automationStatus;
    bool m_isBusy = false;
    bool m_quitting = false;
    QString m_hotkeyConflictWarning;
    QStringList m_osHotkeyConflicts;

    QStringList m_microphones{QStringLiteral("System Default Microphone")};
    QVariantList m_speechModels;
    bool m_modelDownloading = false;
    double m_modelDownloadProgress = 0.0;
    QString m_modelDownloadStatus;

    QVariantList m_historyItems;
    QString m_historyFilter = QStringLiteral("all");
    QString m_historySearch;

    QString m_approvalTitle;
    QString m_approvalActionType;
    QString m_approvalTarget;
    QString m_approvalParams;
    QString m_approvalRisk;

    QString m_toastMessage;
    bool m_toastIsError = false;

    bool m_testingConnection = false;
    QString m_connectionTestResult;
    bool m_connectionTestOk = false;
};

} // namespace Devi
