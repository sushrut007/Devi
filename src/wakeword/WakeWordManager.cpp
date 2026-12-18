#include "wakeword/WakeWordManager.h"

#include "speech/DeviSpeechService.h"
#include "wakeword/SapiWakeWordEngine.h"

namespace Devi {

WakeWordManager::WakeWordManager(SettingsStore* settings, DeviSpeechService* speech, QObject* parent)
    : QObject(parent)
    , m_settings(settings)
    , m_speech(speech)
    , m_engine(std::make_unique<SapiWakeWordEngine>(this)) {

    connect(m_engine.get(), &IWakeWordEngine::wakeWordDetected, this,
            [this](const QString& phrase, double) {
                emit wakeActivated(phrase);
            });
    connect(m_engine.get(), &IWakeWordEngine::statusChanged, this,
            [this](const QString& st) {
                m_statusText = st;
                emit statusChanged(st);
            });

    if (m_speech) {
        connect(m_speech, &DeviSpeechService::passiveAudioFrame,
                this, &WakeWordManager::feedExternalAudio);
    }
    if (m_settings) {
        connect(m_settings, &SettingsStore::wakeWordSettingsChanged,
                this, &WakeWordManager::applySettings);
    }
    applySettings();
}

WakeWordManager::~WakeWordManager() {
    if (m_engine) {
        m_engine->stop();
    }
}

void WakeWordManager::applySettings() {
    if (!m_settings || !m_engine) return;
    m_engine->setSensitivity(m_settings->wakeWordSensitivity());
    m_engine->setTargetPhrases({m_settings->wakeWordPhrase()});

    if (m_settings->wakeWordEnabled()) {
        if (!m_engine->isRunning()) {
            m_engine->start();
        }
        if (m_speech) {
            m_speech->ensurePassiveStreamActive(true);
        }
        m_statusText = QStringLiteral("Listening (%1)").arg(m_settings->wakeWordPhrase());
    } else {
        m_engine->stop();
        if (m_speech) {
            m_speech->ensurePassiveStreamActive(false);
        }
        m_statusText = QStringLiteral("Off");
    }
    emit statusChanged(m_statusText);
}

void WakeWordManager::feedExternalAudio(const QVector<qint16>& pcm16k) {
    if (m_engine && m_engine->isRunning()) {
        m_engine->feedAudio(pcm16k);
    }
}

} // namespace Devi
