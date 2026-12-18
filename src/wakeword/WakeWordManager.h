#pragma once

#include "config/SettingsStore.h"
#include "wakeword/IWakeWordEngine.h"

#include <QObject>
#include <memory>

namespace Devi {

class DeviSpeechService;

class WakeWordManager : public QObject {
    Q_OBJECT
public:
    WakeWordManager(SettingsStore* settings, DeviSpeechService* speech, QObject* parent = nullptr);
    ~WakeWordManager() override;

    void applySettings();
    void feedExternalAudio(const QVector<qint16>& pcm16k);
    QString statusText() const { return m_statusText; }

signals:
    void wakeActivated(const QString& phrase);
    void statusChanged(const QString& status);

private:
    SettingsStore* m_settings = nullptr;
    DeviSpeechService* m_speech = nullptr;
    std::unique_ptr<IWakeWordEngine> m_engine;
    QString m_statusText = QStringLiteral("Off");
};

} // namespace Devi
