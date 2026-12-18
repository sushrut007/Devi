#pragma once

#include "config/SettingsStore.h"
#include "SpeechRecognition/RecognitionSessions.h"

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QVector>
#include <memory>
#include <optional>

class QThread;
class SpeechRecognitionManager;
class ExternalTextInjector;
class GlobalPushToTalkMonitor;

namespace Vaani {
class VaaniModelDownloader;
}

namespace Devi {

class DeviSpeechService : public QObject {
    Q_OBJECT
public:
    explicit DeviSpeechService(SettingsStore* settings, QObject* parent = nullptr);
    ~DeviSpeechService() override;

    void initializeAsync();
    void shutdown();

    bool isReady() const { return m_ready; }
    bool isCapturing() const { return m_capturing; }
    QString statusText() const { return m_statusText; }

    QStringList listMicrophones() const;
    QVariantList modelCatalogEntries() const;

    void startSession(SettingsStore::VoiceMode mode);
    void stopSession();
    void cancelSession();
    void toggleSession(SettingsStore::VoiceMode mode);

    void startDownloadModel(const QString& modelId);
    void cancelDownloadModel();
    bool deleteModel(const QString& modelId);
    void reloadSelectedModel();

    // Shared audio stream control for Wake Word passive listening
    bool ensurePassiveStreamActive(bool active);

signals:
    void readinessChanged(bool ready, const QString& statusText);
    void microphonesUpdated(const QStringList& mics);
    void modelsUpdated(const QVariantList& models);
    void downloadProgress(bool active, double fraction, const QString& statusText);

    void micLevelChanged(double level);
    void sessionStateChanged(bool active, const QString& phase, bool vadDetected,
                             const QString& transcript, bool busy);
    void dictationResultProduced(const QString& text);
    void aiCommandRecognized(const QString& text);
    void speechError(const QString& message);
    void passiveAudioFrame(const QVector<qint16>& pcm);

public slots:
    void applySettings();

private:
    QString resolveModelDirectoryFor(const QString& modelId) const;
    void loadModelDirectoryAsync(const QString& dir, const QString& modelId);
    void finishEngineInit(bool ok, const QString& modelDir, const QString& modelId, const QString& err);

    SettingsStore* m_settings = nullptr;
    std::unique_ptr<SpeechRecognitionManager> m_speechManager;
    std::unique_ptr<ExternalTextInjector> m_textInjector;
    std::unique_ptr<GlobalPushToTalkMonitor> m_dictationPtt;
    std::unique_ptr<GlobalPushToTalkMonitor> m_commandPtt;
    std::unique_ptr<Vaani::VaaniModelDownloader> m_downloader;
    QThread* m_loadThread = nullptr;

    bool m_ready = false;
    bool m_hasAttemptedInit = false;
    bool m_loading = false;
    bool m_pendingReload = false;
    bool m_capturing = false;
    bool m_passiveWakeActive = false;
    bool m_shuttingDown = false;
    QString m_loadedModelId;
    QString m_downloadingModelId;
    std::optional<SettingsStore::VoiceMode> m_pendingStartMode;
    QString m_statusText = QStringLiteral("Initializing speech engine...");
    SettingsStore::VoiceMode m_activeSessionMode = SettingsStore::VoiceMode::AICommand;
};

} // namespace Devi
