#include "ui/viewmodels/AppViewModel.h"

#include "core/AppPaths.h"
#include "logging/DeviLogger.h"

#include <QClipboard>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QSet>
#include <QStandardPaths>
#include <QSysInfo>
#include <QUrl>

namespace Devi {

AppViewModel::AppViewModel(SettingsStore* settings, HistoryStore* history,
                           CredentialStore* credentials, QObject* parent)
    : QObject(parent)
    , m_settings(settings)
    , m_history(history)
    , m_credentials(credentials) {
    m_showWizard = !m_settings->onboardingCompleted();
    updateHotkeyConflicts();
    refreshHistory();
    refreshModels();

    connect(m_history, &HistoryStore::historyChanged, this, &AppViewModel::refreshHistory);
}

void AppViewModel::setCurrentPage(const QString& page) {
    if (m_currentPage != page) {
        m_currentPage = page;
        emit currentPageChanged();
    }
}

void AppViewModel::setEditingProviderId(const QString& id) {
    if (m_editingProviderId != id) {
        m_editingProviderId = id;
        m_connectionTestResult.clear();
        emit editingProviderIdChanged();
        emit connectionTestChanged();
    }
}

void AppViewModel::setShowWizard(bool show) {
    if (m_showWizard != show) {
        m_showWizard = show;
        emit showWizardChanged();
    }
}

void AppViewModel::setFloatingVisible(bool visible) {
    if (m_floatingVisible != visible) {
        m_floatingVisible = visible;
        emit floatingVisibleChanged();
    }
}

QString AppViewModel::appVersion() const {
    return QStringLiteral(DEVI_VERSION_STR);
}

void AppViewModel::setActiveProviderId(const QString& id) {
    m_settings->setActiveProviderId(id);
    emit settingsChanged();
}

QString AppViewModel::activeProviderName() const {
    const QString id = m_settings->activeProviderId();
    if (id == QLatin1String("gemini")) return QStringLiteral("Google Gemini");
    if (id == QLatin1String("openrouter")) return QStringLiteral("OpenRouter");
    if (id == QLatin1String("openai")) return QStringLiteral("OpenAI-Compatible");
    if (id == QLatin1String("local")) return QStringLiteral("Local LLM (Ollama)");
    return id;
}

void AppViewModel::setScreenAccessPaused(bool paused) {
    if (m_screenAccessPaused != paused) {
        m_screenAccessPaused = paused;
        emit settingsChanged();
        showToast(paused ? QStringLiteral("Screen access paused.")
                         : QStringLiteral("Screen access resumed."));
    }
}

void AppViewModel::setVoiceMode(int mode) {
    m_settings->setVoiceMode(static_cast<SettingsStore::VoiceMode>(qBound(0, mode, 1)));
    emit settingsChanged();
}

void AppViewModel::setMicrophoneEndpointId(const QString& id) {
    m_settings->setMicrophoneEndpointId(id);
    emit settingsChanged();
}

void AppViewModel::setDictationHotkey(const QString& hk) {
    m_settings->setDictationHotkey(hk.trimmed());
    updateHotkeyConflicts();
    emit settingsChanged();
}

void AppViewModel::setCommandHotkey(const QString& hk) {
    m_settings->setCommandHotkey(hk.trimmed());
    updateHotkeyConflicts();
    emit settingsChanged();
}

void AppViewModel::setFloatingBarHotkey(const QString& hk) {
    m_settings->setFloatingBarHotkey(hk.trimmed());
    updateHotkeyConflicts();
    emit settingsChanged();
}

void AppViewModel::setEmergencyStopHotkey(const QString& hk) {
    m_settings->setEmergencyStopHotkey(hk.trimmed());
    updateHotkeyConflicts();
    emit settingsChanged();
}

void AppViewModel::setDoubleTapHandsFree(bool enabled) {
    m_settings->setDoubleTapHandsFree(enabled);
    emit settingsChanged();
}

void AppViewModel::setKeystrokeFallback(bool enabled) {
    m_settings->setKeystrokeFallback(enabled);
    emit settingsChanged();
}

void AppViewModel::setPlayAudioChimes(bool enabled) {
    m_settings->setPlayAudioChimes(enabled);
    emit settingsChanged();
}

void AppViewModel::setWakeWordEnabled(bool enabled) {
    m_settings->setWakeWordEnabled(enabled);
    m_wakeWordStatus = enabled ? QStringLiteral("Listening (%1)").arg(m_settings->wakeWordPhrase())
                               : QStringLiteral("Off");
    emit settingsChanged();
    emit statusChanged();
}

void AppViewModel::setWakeWordPhrase(const QString& phrase) {
    m_settings->setWakeWordPhrase(phrase);
    if (m_settings->wakeWordEnabled()) {
        m_wakeWordStatus = QStringLiteral("Listening (%1)").arg(phrase);
        emit statusChanged();
    }
    emit settingsChanged();
}

void AppViewModel::setWakeWordSensitivity(double val) {
    m_settings->setWakeWordSensitivity(qBound(0.2, val, 0.98));
    emit settingsChanged();
}

void AppViewModel::setScreenAwarenessEnabled(bool enabled) {
    m_settings->setScreenAwarenessEnabled(enabled);
    emit settingsChanged();
}

void AppViewModel::setCloudVisionAuthorized(bool enabled) {
    m_settings->setCloudVisionAuthorized(enabled);
    emit settingsChanged();
}

void AppViewModel::setAutomationEnabled(bool enabled) {
    m_settings->setAutomationEnabled(enabled);
    emit settingsChanged();
}

void AppViewModel::setApprovalPolicy(int policy) {
    m_settings->setApprovalPolicy(static_cast<SettingsStore::ApprovalPolicy>(qBound(0, policy, 2)));
    emit settingsChanged();
}

void AppViewModel::setAutomationStepTimeoutMs(int ms) {
    m_settings->setAutomationStepTimeoutMs(qBound(2000, ms, 60000));
    emit settingsChanged();
}

void AppViewModel::setSpeechLanguage(const QString& lang) {
    m_settings->setSpeechLanguage(lang);
    emit settingsChanged();
}

void AppViewModel::setResponseLanguage(const QString& lang) {
    m_settings->setResponseLanguage(lang);
    emit settingsChanged();
}

void AppViewModel::setSelectedModelId(const QString& id) {
    m_settings->setSelectedModelId(id);
    emit modelsChanged();
    emit settingsChanged();
}

void AppViewModel::setLaunchOnStartup(bool enabled) {
    m_settings->setLaunchOnStartup(enabled);
    SettingsStore::applyWindowsAutoStart(enabled);
    emit settingsChanged();
}

void AppViewModel::setStartMinimizedToTray(bool enabled) {
    m_settings->setStartMinimizedToTray(enabled);
    emit settingsChanged();
}

void AppViewModel::setFloatingBarAutoHide(bool enabled) {
    m_settings->setFloatingBarAutoHide(enabled);
    emit settingsChanged();
}

void AppViewModel::setLogLevel(int level) {
    m_settings->setLogLevel(qBound(0, level, 3));
    DeviLogger::setMinLevel(static_cast<DeviLogger::Level>(m_settings->logLevel()));
    emit settingsChanged();
}

void AppViewModel::setAiTimeoutSeconds(int seconds) {
    m_settings->setAiTimeoutSeconds(qBound(10, seconds, 180));
    emit settingsChanged();
}

QVariantList AppViewModel::providerCards() const {
    const QString active = m_settings->activeProviderId();
    struct Info {
        const char* id;
        const char* name;
        const char* subtitle;
        bool requiresKey;
    };
    const Info infos[] = {
        {"gemini", "Google Gemini", "Multimodal vision, streaming SSE, and function calling", true},
        {"openrouter", "OpenRouter", "Unified gateway to Claude, GPT, Gemini, and open models", true},
        {"openai", "OpenAI-Compatible", "OpenAI API or any custom /v1/chat/completions server", true},
        {"local", "Local LLM (Ollama)", "100% offline reasoning via local Ollama instance", false},
    };
    QVariantList list;
    for (const auto& info : infos) {
        const QString id = QString::fromLatin1(info.id);
        const bool keyOk = !info.requiresKey || m_credentials->hasSecret(QStringLiteral("provider_%1").arg(id));
        QVariantMap m;
        m[QStringLiteral("id")] = id;
        m[QStringLiteral("name")] = QString::fromLatin1(info.name);
        m[QStringLiteral("subtitle")] = QString::fromLatin1(info.subtitle);
        m[QStringLiteral("requiresKey")] = info.requiresKey;
        m[QStringLiteral("configured")] = keyOk;
        m[QStringLiteral("active")] = (id == active);
        m[QStringLiteral("model")] = m_settings->providerModel(id);
        m[QStringLiteral("baseUrl")] = m_settings->providerBaseUrl(id);
        list.push_back(m);
    }
    return list;
}

bool AppViewModel::vanniModelsAvailable() const {
    const QDir vDir(AppPaths::vanniModelsDir());
    return vDir.exists() && !vDir.entryList({QStringLiteral("*.bin")}, QDir::Files).isEmpty();
}

QString AppViewModel::modelsDirectory() const {
    return AppPaths::modelsDir();
}

void AppViewModel::setHistoryFilter(const QString& filter) {
    if (m_historyFilter != filter) {
        m_historyFilter = filter;
        refreshHistory();
    }
}

void AppViewModel::setHistorySearch(const QString& search) {
    if (m_historySearch != search) {
        m_historySearch = search;
        refreshHistory();
    }
}

void AppViewModel::openProviderConfig(const QString& providerId) {
    setEditingProviderId(providerId);
    setCurrentPage(QStringLiteral("provider_config"));
}

QVariantMap AppViewModel::getProviderConfig(const QString& providerId) const {
    QVariantMap m;
    m[QStringLiteral("id")] = providerId;
    m[QStringLiteral("baseUrl")] = m_settings->providerBaseUrl(providerId);
    m[QStringLiteral("model")] = m_settings->providerModel(providerId);
    m[QStringLiteral("vision")] = m_settings->providerVisionEnabled(providerId);
    m[QStringLiteral("tools")] = m_settings->providerToolsEnabled(providerId);
    m[QStringLiteral("hasKey")] = m_credentials->hasSecret(QStringLiteral("provider_%1").arg(providerId));
    return m;
}

void AppViewModel::saveProviderConfig(const QString& providerId, const QString& baseUrl,
                                        const QString& model, bool vision, bool tools,
                                        const QString& apiKey) {
    m_settings->setProviderBaseUrl(providerId, baseUrl.trimmed());
    m_settings->setProviderModel(providerId, model.trimmed());
    m_settings->setProviderVisionEnabled(providerId, vision);
    m_settings->setProviderToolsEnabled(providerId, tools);
    if (!apiKey.trimmed().isEmpty()) {
        const auto res = m_credentials->setSecret(QStringLiteral("provider_%1").arg(providerId), apiKey.trimmed());
        if (!res.isOk()) {
            showToast(res.error().message, true);
            return;
        }
    }
    m_settings->setActiveProviderId(providerId);
    emit settingsChanged();
    showToast(QStringLiteral("Saved %1 configuration securely.").arg(providerId));
}

void AppViewModel::clearProviderApiKey(const QString& providerId) {
    m_credentials->removeSecret(QStringLiteral("provider_%1").arg(providerId));
    emit settingsChanged();
    showToast(QStringLiteral("Removed stored API key for %1.").arg(providerId));
}

void AppViewModel::testProviderConnection(const QString& providerId) {
    setConnectionTestFeedback(true, false, QStringLiteral("Testing connection..."));
    emit testProviderRequested(providerId);
}

void AppViewModel::addBlockedApp(const QString& appName) {
    const QString trimmed = appName.trimmed();
    if (trimmed.isEmpty()) return;
    QStringList apps = m_settings->blockedApps();
    if (!apps.contains(trimmed, Qt::CaseInsensitive)) {
        apps.push_back(trimmed);
        m_settings->setBlockedApps(apps);
        emit settingsChanged();
    }
}

void AppViewModel::removeBlockedApp(const QString& appName) {
    QStringList apps = m_settings->blockedApps();
    apps.removeAll(appName);
    m_settings->setBlockedApps(apps);
    emit settingsChanged();
}

void AppViewModel::submitTextCommand(const QString& text) {
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) return;
    emit textCommandSubmitted(trimmed);
}

void AppViewModel::toggleVoiceCapture() {
    emit voiceCaptureToggleRequested();
}

void AppViewModel::stopCurrentOperation() {
    emit emergencyStopRequested();
}

void AppViewModel::copyToClipboard(const QString& text) {
    if (auto* cb = QGuiApplication::clipboard()) {
        cb->setText(text);
        showToast(QStringLiteral("Copied to clipboard."));
    }
}

void AppViewModel::refreshMicrophones() {
    emit refreshMicrophonesRequested();
}

void AppViewModel::refreshModels() {
    const QString baseDir = AppPaths::modelsDir();
    const QString legacyDir = QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation))
                                  .filePath(QStringLiteral("models"));
    const QString vanniDir = AppPaths::vanniModelsDir();

    auto checkInstalled = [&](const QString& id, const QString& fileName) {
        for (const QString& root : {baseDir, legacyDir, vanniDir}) {
            const QString p1 = QDir(root).filePath(id + QLatin1Char('/') + fileName);
            const QString p2 = QDir(root).filePath(fileName);
            if (QFile::exists(p1) || QFile::exists(p2)) {
                return true;
            }
        }
        return false;
    };
    const QVariantList defaults = {
        QVariantMap{{QStringLiteral("id"), QStringLiteral("tiny-q8")},
                    {QStringLiteral("title"), QStringLiteral("Tiny (Quantized Q8)")},
                    {QStringLiteral("hint"), QStringLiteral("Fastest startup, lowest RAM (~45 MB)")},
                    {QStringLiteral("fileName"), QStringLiteral("ggml-tiny-q8_0.bin")},
                    {QStringLiteral("sizeLabel"), QStringLiteral("~45 MB")},
                    {QStringLiteral("installed"), checkInstalled(QStringLiteral("tiny-q8"), QStringLiteral("ggml-tiny-q8_0.bin"))}},
        QVariantMap{{QStringLiteral("id"), QStringLiteral("base-q8")},
                    {QStringLiteral("title"), QStringLiteral("Base (Recommended)")},
                    {QStringLiteral("hint"), QStringLiteral("Balanced accuracy & speed (~80 MB)")},
                    {QStringLiteral("fileName"), QStringLiteral("ggml-base-q8_0.bin")},
                    {QStringLiteral("sizeLabel"), QStringLiteral("~80 MB")},
                    {QStringLiteral("installed"), checkInstalled(QStringLiteral("base-q8"), QStringLiteral("ggml-base-q8_0.bin"))}},
        QVariantMap{{QStringLiteral("id"), QStringLiteral("small-q8")},
                    {QStringLiteral("title"), QStringLiteral("Small (High Accuracy)")},
                    {QStringLiteral("hint"), QStringLiteral("Best for Hindi/Hinglish accents (~260 MB)")},
                    {QStringLiteral("fileName"), QStringLiteral("ggml-small-q8_0.bin")},
                    {QStringLiteral("sizeLabel"), QStringLiteral("~260 MB")},
                    {QStringLiteral("installed"), checkInstalled(QStringLiteral("small-q8"), QStringLiteral("ggml-small-q8_0.bin"))}}
    };
    m_speechModels = defaults;
    emit modelsChanged();
}

void AppViewModel::importModelsFromVanni() {
    const QDir src(AppPaths::vanniModelsDir());
    if (!src.exists()) {
        showToast(QStringLiteral("No existing Vanni models found."), true);
        return;
    }
    int copied = 0;
    const QString dstRoot = AppPaths::modelsDir();
    for (const QFileInfo& sub : src.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString targetDir = QDir(dstRoot).filePath(sub.fileName());
        QDir().mkpath(targetDir);
        for (const QFileInfo& file : QDir(sub.absoluteFilePath()).entryInfoList({QStringLiteral("*.bin")}, QDir::Files)) {
            const QString dstFile = QDir(targetDir).filePath(file.fileName());
            if (!QFile::exists(dstFile) && QFile::copy(file.absoluteFilePath(), dstFile)) {
                ++copied;
            }
        }
    }
    for (const QFileInfo& file : src.entryInfoList({QStringLiteral("*.bin")}, QDir::Files)) {
        const QString dstFile = QDir(dstRoot).filePath(file.fileName());
        if (!QFile::exists(dstFile) && QFile::copy(file.absoluteFilePath(), dstFile)) {
            ++copied;
        }
    }
    m_speechModels.clear();
    refreshModels();
    showToast(QStringLiteral("Imported %1 Vanni model file(s).").arg(copied));
}

void AppViewModel::downloadModel(const QString& modelId) {
    emit downloadModelRequested(modelId);
}

void AppViewModel::cancelModelDownload() {
    emit cancelModelDownloadRequested();
}

void AppViewModel::deleteModel(const QString& modelId) {
    emit deleteModelRequested(modelId);
}

void AppViewModel::refreshHistory() {
    const auto entries = m_history->listEntries(m_historyFilter, m_historySearch, 200);
    QVariantList list;
    list.reserve(entries.size());
    for (const auto& e : entries) {
        QVariantMap m;
        m[QStringLiteral("id")] = e.id;
        m[QStringLiteral("timestamp")] = QDateTime::fromMSecsSinceEpoch(e.createdAtMs).toString(QStringLiteral("MMM d, hh:mm:ss"));
        m[QStringLiteral("kind")] = e.kind;
        m[QStringLiteral("inputText")] = e.inputText;
        m[QStringLiteral("outputText")] = e.outputText;
        m[QStringLiteral("providerId")] = e.providerId;
        m[QStringLiteral("status")] = e.status;
        list.push_back(m);
    }
    m_historyItems = std::move(list);
    emit historyChanged();
}

void AppViewModel::deleteHistoryItem(qint64 id) {
    m_history->removeEntry(id);
}

void AppViewModel::clearHistory() {
    if (m_history->clearAll()) {
        showToast(QStringLiteral("Activity history cleared."));
    }
}

void AppViewModel::wipeAllCredentials() {
    m_credentials->clearAll();
    emit settingsChanged();
    showToast(QStringLiteral("All stored API credentials removed from Windows Credential Manager."));
}

void AppViewModel::finishWizard() {
    m_settings->setOnboardingCompleted(true);
    setShowWizard(false);
    showToast(QStringLiteral("Devi setup complete!"));
}

void AppViewModel::openLogsFolder() {
    QDesktopServices::openUrl(QUrl::fromLocalFile(AppPaths::logsDir()));
}

void AppViewModel::openWindowsMicPrivacy() {
    QDesktopServices::openUrl(QUrl(QStringLiteral("ms-settings:privacy-microphone")));
}

QString AppViewModel::exportDiagnosticSummary() const {
    return QStringLiteral(
               "Devi Version: %1\nOS: %2 (%3)\nModels Dir: %4\nLogs Dir: %5\nActive Provider: %6\nSpeech Status: %7\n")
        .arg(appVersion(), QSysInfo::prettyProductName(), QSysInfo::currentCpuArchitecture(),
             AppPaths::modelsDir(), AppPaths::logsDir(), activeProviderName(), m_speechEngineStatus);
}

void AppViewModel::approvePendingAction() {
    m_approvalPending = false;
    emit approvalChanged();
    emit approvalDecisionMade(true);
}

void AppViewModel::denyPendingAction() {
    m_approvalPending = false;
    emit approvalChanged();
    emit approvalDecisionMade(false);
}

void AppViewModel::showToast(const QString& message, bool isError) {
    m_toastMessage = message;
    m_toastIsError = isError;
    emit toastChanged();
}

void AppViewModel::setSpeechState(bool ready, const QString& statusText) {
    m_speechReady = ready;
    m_speechEngineStatus = statusText;
    emit statusChanged();
}

void AppViewModel::setWakeWordState(const QString& statusText) {
    m_wakeWordStatus = statusText;
    emit statusChanged();
}

void AppViewModel::setMicLevel(double level) {
    m_micLevel = qBound(0.0, level, 1.0);
    emit micLevelChanged();
}

void AppViewModel::setVoiceSessionState(bool active, const QString& phase, bool vadDetected,
                                        const QString& transcript, bool busy) {
    m_voiceSessionActive = active;
    m_voiceSessionPhase = phase;
    m_vadSpeechDetected = vadDetected;
    m_liveTranscript = transcript;
    m_isBusy = busy;
    emit voiceSessionChanged();
}

void AppViewModel::setAssistantResponse(const QString& reply, const QString& autoStatus) {
    m_assistantReply = reply;
    m_automationStatus = autoStatus;
    emit assistantReplyChanged();
}

void AppViewModel::setMicrophones(const QStringList& mics) {
    m_microphones = mics.isEmpty() ? QStringList{QStringLiteral("System Default Microphone")} : mics;
    emit microphonesChanged();
}

void AppViewModel::setSpeechModels(const QVariantList& models) {
    m_speechModels = models;
    emit modelsChanged();
}

void AppViewModel::setModelDownloadState(bool downloading, double progress, const QString& statusText) {
    m_modelDownloading = downloading;
    m_modelDownloadProgress = progress;
    m_modelDownloadStatus = statusText;
    emit modelsChanged();
}

void AppViewModel::setConnectionTestFeedback(bool testing, bool ok, const QString& message) {
    m_testingConnection = testing;
    m_connectionTestOk = ok;
    m_connectionTestResult = message;
    if (!testing) {
        m_connectionStatus = ok ? QStringLiteral("Connected") : QStringLiteral("Check configuration");
        emit statusChanged();
    }
    emit connectionTestChanged();
}

void AppViewModel::setPendingApproval(bool pending, const QString& title, const QString& actionType,
                                      const QString& target, const QString& params, const QString& risk) {
    m_approvalPending = pending;
    m_approvalTitle = title;
    m_approvalActionType = actionType;
    m_approvalTarget = target;
    m_approvalParams = params;
    m_approvalRisk = risk;
    emit approvalChanged();
}

void AppViewModel::setFloatingPosition(const QPoint& pos) {
    m_settings->setFloatingBarPosition(pos);
}

void AppViewModel::markQuitting() {
    m_quitting = true;
    emit quittingChanged();
}

void AppViewModel::setOsHotkeyConflicts(const QStringList& conflicts) {
    m_osHotkeyConflicts = conflicts;
    updateHotkeyConflicts();
    emit settingsChanged();
}

void AppViewModel::updateHotkeyConflicts() {
    const QStringList keys = {
        m_settings->dictationHotkey().toLower(),
        m_settings->commandHotkey().toLower(),
        m_settings->floatingBarHotkey().toLower(),
        m_settings->emergencyStopHotkey().toLower()
    };
    QSet<QString> seen;
    QStringList warnings;
    for (const QString& k : keys) {
        if (k.isEmpty()) continue;
        if (seen.contains(k)) {
            warnings.push_back(QStringLiteral("Duplicate shortcut configured: %1").arg(k));
        }
        seen.insert(k);
    }
    warnings.append(m_osHotkeyConflicts);
    m_hotkeyConflictWarning = warnings.join(QStringLiteral(" • "));
}

} // namespace Devi
