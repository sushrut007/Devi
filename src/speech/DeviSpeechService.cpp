#include "speech/DeviSpeechService.h"

#include "AudioProcessing/audioprocessor.h"
#include "core/AppPaths.h"
#include "Injection/ExternalTextInjector.h"
#include "Input/GlobalPushToTalkMonitor.h"
#include "Input/VaaniHotkey.h"
#include "logging/DeviLogger.h"
#include "Models/VaaniModelCatalog.h"
#include "Models/VaaniModelDownloader.h"
#include "SpeechRecognition/SileroVad.h"
#include "SpeechRecognition/speechrecognitionmanager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QMetaObject>
#include <QStandardPaths>
#include <QThread>

namespace Devi {

namespace {
VaaniHotkey parseHotkeyString(const QString& text, const VaaniHotkey& fallback) {
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty()) return fallback;

    VaaniHotkey hk;
    const QStringList parts = trimmed.split(QLatin1Char('+'), Qt::SkipEmptyParts);
    for (const QString& rawPart : parts) {
        const QString p = rawPart.trimmed().toUpper();
        if (p == QLatin1String("CTRL") || p == QLatin1String("CONTROL")) hk.virtualKeys.push_back(0x11);
        else if (p == QLatin1String("SHIFT")) hk.virtualKeys.push_back(0x10);
        else if (p == QLatin1String("ALT")) hk.virtualKeys.push_back(0x12);
        else if (p == QLatin1String("WIN") || p == QLatin1String("META")) hk.virtualKeys.push_back(0x5B);
        else if (p == QLatin1String("SPACE")) hk.virtualKeys.push_back(0x20);
        else if (p.startsWith(QLatin1Char('F')) && p.size() <= 3) {
            bool ok = false;
            const int fnum = p.mid(1).toInt(&ok);
            if (ok && fnum >= 1 && fnum <= 24) {
                hk.virtualKeys.push_back(0x6F + fnum);
            }
        } else if (p.size() == 1) {
            const QChar c = p.at(0);
            if ((c >= QLatin1Char('A') && c <= QLatin1Char('Z')) ||
                (c >= QLatin1Char('0') && c <= QLatin1Char('9'))) {
                hk.virtualKeys.push_back(c.unicode());
            }
        }
    }
    return hk.isValid() ? hk : VaaniHotkey::fromStorage(trimmed, fallback);
}
} // namespace

DeviSpeechService::DeviSpeechService(SettingsStore* settings, QObject* parent)
    : QObject(parent)
    , m_settings(settings)
    , m_speechManager(std::make_unique<SpeechRecognitionManager>(nullptr))
    , m_textInjector(std::make_unique<ExternalTextInjector>(this))
    , m_dictationPtt(std::make_unique<GlobalPushToTalkMonitor>(this))
    , m_commandPtt(std::make_unique<GlobalPushToTalkMonitor>(this))
    , m_downloader(std::make_unique<Vaani::VaaniModelDownloader>(this)) {

    connect(m_speechManager.get(), &SpeechRecognitionManager::microphoneLevelChanged, this,
            [this](float lvl) { emit micLevelChanged(static_cast<double>(lvl)); });

    connect(m_speechManager.get(), &SpeechRecognitionManager::speechActivityDetected, this, [this]() {
        if (m_capturing) {
            emit sessionStateChanged(true, QStringLiteral("Speech Detected"), true, QString(), false);
        }
    });

    connect(m_speechManager.get(), &SpeechRecognitionManager::recognitionStarted, this, [this]() {
        m_capturing = true;
        emit sessionStateChanged(true,
                                 m_activeSessionMode == SettingsStore::VoiceMode::Dictation
                                     ? QStringLiteral("Dictating...")
                                     : QStringLiteral("Listening..."),
                                 false, QString(), false);
    });

    connect(m_speechManager.get(), &SpeechRecognitionManager::recognitionStopped, this, [this]() {
        m_capturing = false;
        emit sessionStateChanged(false, QStringLiteral("Transcribing..."), false, QString(), true);
    });

    connect(m_speechManager.get(), &SpeechRecognitionManager::sessionFinished, this,
            [this](RecognitionOwner) {
                m_textInjector->setExternalDictationSessionActive(false);
                if (!m_capturing) {
                    emit sessionStateChanged(false, QStringLiteral("Idle"), false, QString(), false);
                }
            });

    connect(m_speechManager.get(), &SpeechRecognitionManager::recognitionResult, this,
            [this](const QString& text, bool isFinal, RecognitionOwner owner) {
                if (owner == RecognitionOwner::None || text.trimmed().isEmpty()) {
                    return;
                }
                emit sessionStateChanged(m_capturing,
                                         isFinal ? QStringLiteral("Recognized") : QStringLiteral("Listening..."),
                                         true, text, false);
                if (!isFinal) {
                    return;
                }
                if (owner == RecognitionOwner::FloatingBar) {
                    m_textInjector->enqueueFinalPhrase(text);
                    emit dictationResultProduced(text);
                } else if (owner == RecognitionOwner::Editor) {
                    emit aiCommandRecognized(text);
                }
            });

    connect(m_speechManager.get(), &SpeechRecognitionManager::errorOccurred, this,
            [this](const QString& msg) {
                qCWarning(lcDeviSpeech) << "Speech error:" << msg;
                emit speechError(msg);
            });

    connect(m_textInjector.get(), &ExternalTextInjector::injectionFailed, this,
            [this](const QString& msg) { emit speechError(msg); });

    if (auto* audio = m_speechManager->audioProcessor()) {
        connect(audio, &AudioProcessor::audioDataReady, this,
                [this](const QVector<qint16>& pcm) {
                    if (m_passiveWakeActive && !m_capturing) {
                        emit passiveAudioFrame(pcm);
                    }
                });
    }

    // Wire Mode A (Dictation) PTT monitor
    connect(m_dictationPtt.get(), &GlobalPushToTalkMonitor::holdStarted, this, [this]() {
        startSession(SettingsStore::VoiceMode::Dictation);
    });
    connect(m_dictationPtt.get(), &GlobalPushToTalkMonitor::holdEnded, this,
            &DeviSpeechService::stopSession);
    connect(m_dictationPtt.get(), &GlobalPushToTalkMonitor::holdCancelled, this,
            &DeviSpeechService::cancelSession);
    connect(m_dictationPtt.get(), &GlobalPushToTalkMonitor::holdToggled, this, [this]() {
        toggleSession(SettingsStore::VoiceMode::Dictation);
    });

    // Wire Mode B (AI Command) PTT monitor
    connect(m_commandPtt.get(), &GlobalPushToTalkMonitor::holdStarted, this, [this]() {
        startSession(SettingsStore::VoiceMode::AICommand);
    });
    connect(m_commandPtt.get(), &GlobalPushToTalkMonitor::holdEnded, this,
            &DeviSpeechService::stopSession);
    connect(m_commandPtt.get(), &GlobalPushToTalkMonitor::holdCancelled, this,
            &DeviSpeechService::cancelSession);
    connect(m_commandPtt.get(), &GlobalPushToTalkMonitor::holdToggled, this, [this]() {
        toggleSession(SettingsStore::VoiceMode::AICommand);
    });

    // Downloader signals
    connect(m_downloader.get(), &Vaani::VaaniModelDownloader::statusChanged, this,
            [this](const QString& st) { emit downloadProgress(true, 0.0, st); });
    connect(m_downloader.get(), &Vaani::VaaniModelDownloader::progressChanged, this,
            [this](qint64 rec, qint64 tot) {
                const double frac = tot > 0 ? qBound(0.0, static_cast<double>(rec) / tot, 1.0) : 0.0;
                emit downloadProgress(true, frac, QStringLiteral("Downloading speech models... %1%").arg(int(frac * 100)));
            });
    connect(m_downloader.get(), &Vaani::VaaniModelDownloader::finishedSuccess, this,
            [this](const QString&) {
                emit downloadProgress(false, 1.0, QStringLiteral("Download complete"));
                if (!m_downloadingModelId.isEmpty() && m_settings) {
                    m_settings->setSelectedModelId(m_downloadingModelId);
                    m_downloadingModelId.clear();
                }
                emit modelsUpdated(modelCatalogEntries());
                reloadSelectedModel();
            });
    connect(m_downloader.get(), &Vaani::VaaniModelDownloader::failed, this,
            [this](const QString& err) {
                m_downloadingModelId.clear();
                emit downloadProgress(false, 0.0, err);
                emit speechError(err);
            });

    connect(m_settings, &SettingsStore::settingsChanged, this, &DeviSpeechService::applySettings);
    applySettings();
}

DeviSpeechService::~DeviSpeechService() {
    shutdown();
}

void DeviSpeechService::shutdown() {
    if (m_shuttingDown) return;
    m_shuttingDown = true;
    m_passiveWakeActive = false;
    m_dictationPtt->setSuspended(true);
    m_commandPtt->setSuspended(true);
    m_downloader->cancel();
    if (m_loadThread && m_loadThread->isRunning()) {
        m_loadThread->quit();
        m_loadThread->wait(5000);
    }
    if (m_speechManager) {
        m_speechManager->stop();
        m_speechManager.reset();
    }
}

QString DeviSpeechService::resolveModelDirectoryFor(const QString& modelId) const {
    const Vaani::ModelOffer offer = Vaani::offerById(modelId);
    QStringList roots = {AppPaths::modelsDir()};
    if (qEnvironmentVariableIsEmpty("DEVI_DATA_DIR")) {
        const QString legacyModels = QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation))
                                         .filePath(QStringLiteral("models"));
        if (!roots.contains(legacyModels)) {
            roots.push_back(legacyModels);
        }
        roots.push_back(AppPaths::vanniModelsDir());
    }
    const QString sileroName = Vaani::sileroVadFileName();
    for (const QString& root : roots) {
        const QString sub = QDir(root).filePath(modelId);
        if (QFile::exists(QDir(sub).filePath(offer.whisperFileName)) &&
            QFile::exists(QDir(sub).filePath(sileroName))) {
            return sub;
        }
        if (QFile::exists(QDir(root).filePath(offer.whisperFileName)) &&
            QFile::exists(QDir(root).filePath(sileroName))) {
            return root;
        }
    }
    // Fallback if Whisper binary exists even before Silero VAD was placed beside it
    for (const QString& root : roots) {
        const QString sub = QDir(root).filePath(modelId);
        if (QFile::exists(QDir(sub).filePath(offer.whisperFileName))) {
            return sub;
        }
    }
    return QString();
}

void DeviSpeechService::initializeAsync() {
    m_hasAttemptedInit = true;
    const QString modelId = m_settings->selectedModelId();
    const QString dir = resolveModelDirectoryFor(modelId);
    emit microphonesUpdated(listMicrophones());
    emit modelsUpdated(modelCatalogEntries());

    if (dir.isEmpty()) {
        m_ready = false;
        m_statusText = QStringLiteral("No speech model installed (download or import from Vanni)");
        emit readinessChanged(false, m_statusText);
        return;
    }

    loadModelDirectoryAsync(dir, modelId);
}

void DeviSpeechService::loadModelDirectoryAsync(const QString& dir, const QString& modelId) {
    if (m_shuttingDown) return;
    if (m_loading) {
        m_pendingReload = true;
        return;
    }

    m_loading = true;
    m_ready = false;
    m_statusText = QStringLiteral("Loading Vanni Whisper (%1)...").arg(modelId);
    emit readinessChanged(false, m_statusText);

    if (m_loadThread && m_loadThread->isRunning()) {
        m_loadThread->quit();
        m_loadThread->wait(5000);
    }

    m_loadThread = new QThread(this);
    m_speechManager->moveToThread(m_loadThread);

    const QString initPath = QDir::cleanPath(dir) + QLatin1Char('/');
    connect(m_loadThread, &QThread::started, m_speechManager.get(), [this, initPath, modelId]() {
        const bool ok = m_speechManager->isInitialized()
            ? m_speechManager->reloadWhisperModel(initPath)
            : m_speechManager->initialize(initPath);

        if (auto* app = QCoreApplication::instance()) {
            m_speechManager->moveToThread(app->thread());
        }
        QMetaObject::invokeMethod(
            this,
            [this, ok, initPath, modelId]() {
                finishEngineInit(ok, initPath, modelId,
                                 ok ? QString() : QStringLiteral("Failed to initialize Whisper/Audio engine."));
            },
            Qt::QueuedConnection);
    });
    connect(m_loadThread, &QThread::finished, m_loadThread, &QObject::deleteLater);
    connect(m_loadThread, &QThread::finished, this, [this]() { m_loadThread = nullptr; });
    m_loadThread->start();
}

void DeviSpeechService::finishEngineInit(bool ok, const QString& modelDir, const QString& modelId,
                                         const QString& err) {
    if (m_loadThread) {
        m_loadThread->quit();
    }
    m_loading = false;
    if (m_shuttingDown) return;

    m_ready = ok;
    if (ok) {
        m_loadedModelId = modelId;
    }
    m_statusText = ok
        ? QStringLiteral("Ready (%1)").arg(modelId)
        : (err.isEmpty() ? QStringLiteral("Speech initialization failed") : err);
    qCInfo(lcDeviSpeech) << "Vanni speech engine init:" << ok << "model:" << modelId << "dir:" << modelDir;
    applySettings();
    emit readinessChanged(m_ready, m_statusText);
    emit microphonesUpdated(listMicrophones());
    emit modelsUpdated(modelCatalogEntries());

    if (m_pendingReload) {
        m_pendingReload = false;
        reloadSelectedModel();
        return;
    }

    if (m_ready && m_pendingStartMode.has_value()) {
        const auto mode = *m_pendingStartMode;
        m_pendingStartMode.reset();
        startSession(mode);
    }
}

void DeviSpeechService::applySettings() {
    m_textInjector->setKeystrokeFallbackEnabled(m_settings->keystrokeFallback());
    m_dictationPtt->setDoubleTapToggleEnabled(m_settings->doubleTapHandsFree());
    m_commandPtt->setDoubleTapToggleEnabled(false);

    const VaaniHotkey hkDict = parseHotkeyString(m_settings->dictationHotkey(), VaaniHotkey::defaultPushToTalk());
    if (!hkDict.isEmpty()) m_dictationPtt->setHotkey(hkDict);
    const VaaniHotkey hkCmd = parseHotkeyString(m_settings->commandHotkey(), VaaniHotkey{{0x78}}); // VK_F9
    if (!hkCmd.isEmpty()) m_commandPtt->setHotkey(hkCmd);

    if (m_speechManager) {
        m_speechManager->setDictationLanguage(m_settings->speechLanguage());
        m_speechManager->setPreferredMicrophone(m_settings->microphoneEndpointId());
        if (m_hasAttemptedInit && !m_loading &&
            (m_loadedModelId != m_settings->selectedModelId() || !m_ready) &&
            !resolveModelDirectoryFor(m_settings->selectedModelId()).isEmpty()) {
            reloadSelectedModel();
        }
    }
}

QStringList DeviSpeechService::listMicrophones() const {
    QStringList out{QStringLiteral("System Default Microphone")};
    if (m_speechManager) {
        for (const QString& dev : m_speechManager->listAudioDevices()) {
            if (!dev.trimmed().isEmpty() && !out.contains(dev)) {
                out.push_back(dev);
            }
        }
    }
    return out;
}

QVariantList DeviSpeechService::modelCatalogEntries() const {
    QVariantList list;
    for (const auto& offer : Vaani::modelCatalog()) {
        const QString dir = resolveModelDirectoryFor(offer.id);
        const bool installed = !dir.isEmpty();
        const double mb = offer.approximateBytes / (1024.0 * 1024.0);
        QVariantMap m;
        m[QStringLiteral("id")] = offer.id;
        m[QStringLiteral("title")] = offer.title;
        m[QStringLiteral("hint")] = offer.hint;
        m[QStringLiteral("fileName")] = offer.whisperFileName;
        m[QStringLiteral("sizeLabel")] = QStringLiteral("~%1 MB").arg(QString::number(mb, 'f', 0));
        m[QStringLiteral("installed")] = installed;
        list.push_back(m);
    }
    return list;
}

void DeviSpeechService::startSession(SettingsStore::VoiceMode mode) {
    if (!m_ready) {
        const QString modelId = m_settings->selectedModelId();
        const QString dir = resolveModelDirectoryFor(modelId);
        if (m_loading) {
            m_pendingStartMode = mode;
            emit sessionStateChanged(false, QStringLiteral("Loading speech model..."), false, QString(), true);
            return;
        }
        if (!dir.isEmpty()) {
            m_pendingStartMode = mode;
            loadModelDirectoryAsync(dir, modelId);
            emit sessionStateChanged(false, QStringLiteral("Loading speech model..."), false, QString(), true);
            return;
        }
        emit speechError(QStringLiteral("Speech model not ready. Download or import a model in Speech Models."));
        return;
    }
    if (m_capturing) {
        return;
    }
    m_activeSessionMode = mode;
    const bool isDictation = (mode == SettingsStore::VoiceMode::Dictation);
    m_speechManager->setWhisperRawMode(!isDictation);
    m_textInjector->setExternalDictationSessionActive(isDictation);

    const RecognitionOwner owner = isDictation ? RecognitionOwner::FloatingBar : RecognitionOwner::Editor;
    const CtrlMode ctrl = isDictation ? CtrlMode::AlwaysDictation : CtrlMode::AlwaysCommand;
    if (!m_speechManager->start(owner, ctrl)) {
        m_textInjector->setExternalDictationSessionActive(false);
        emit speechError(QStringLiteral("Failed to start audio capture. Check microphone permissions."));
    }
}

void DeviSpeechService::stopSession() {
    if (!m_capturing) return;
    m_speechManager->stop();
}

void DeviSpeechService::cancelSession() {
    m_textInjector->setExternalDictationSessionActive(false);
    m_speechManager->cancel();
    m_capturing = false;
    emit sessionStateChanged(false, QStringLiteral("Cancelled"), false, QString(), false);
}

void DeviSpeechService::toggleSession(SettingsStore::VoiceMode mode) {
    if (m_capturing) {
        stopSession();
    } else {
        startSession(mode);
    }
}

void DeviSpeechService::startDownloadModel(const QString& modelId) {
    m_downloadingModelId = modelId;
    const Vaani::ModelOffer offer = Vaani::offerById(modelId);
    m_downloader->startDownload(offer);
}

void DeviSpeechService::cancelDownloadModel() {
    m_downloadingModelId.clear();
    m_downloader->cancel();
    emit downloadProgress(false, 0.0, QStringLiteral("Download cancelled"));
}

bool DeviSpeechService::deleteModel(const QString& modelId) {
    const QString dir = QDir(AppPaths::modelsDir()).filePath(modelId);
    if (!QDir(dir).exists()) return false;
    const bool ok = QDir(dir).removeRecursively();
    if (ok && m_loadedModelId == modelId) {
        m_loadedModelId.clear();
        m_ready = false;
        m_statusText = QStringLiteral("Speech model removed");
        emit readinessChanged(false, m_statusText);
    }
    emit modelsUpdated(modelCatalogEntries());
    return ok;
}

void DeviSpeechService::reloadSelectedModel() {
    const QString modelId = m_settings->selectedModelId();
    const QString dir = resolveModelDirectoryFor(modelId);
    if (dir.isEmpty()) {
        m_ready = false;
        m_statusText = QStringLiteral("Speech model not found");
        emit readinessChanged(false, m_statusText);
        emit modelsUpdated(modelCatalogEntries());
        return;
    }
    loadModelDirectoryAsync(dir, modelId);
}

bool DeviSpeechService::ensurePassiveStreamActive(bool active) {
    m_passiveWakeActive = active;
    if (!m_speechManager || !m_speechManager->audioProcessor()) {
        return false;
    }
    auto* audio = m_speechManager->audioProcessor();
    if (active && !audio->isCapturing() && !m_capturing) {
        audio->initialize(16000.0f);
        return audio->start();
    }
    if (!active && audio->isCapturing() && !m_capturing) {
        audio->stop();
    }
    return true;
}

} // namespace Devi
