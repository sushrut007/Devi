#pragma once

#include "wakeword/IWakeWordEngine.h"

#include <atomic>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

namespace Devi {

class SapiWakeWordEngine : public IWakeWordEngine {
    Q_OBJECT
public:
    explicit SapiWakeWordEngine(QObject* parent = nullptr);
    ~SapiWakeWordEngine() override;

    bool isAvailable() const override;
    bool start() override;
    void stop() override;
    bool isRunning() const override { return m_running.load(); }

    void setTargetPhrases(const QStringList& phrases) override;
    void setSensitivity(double sensitivity) override;
    void feedAudio(const QVector<qint16>& pcm16k) override;

    QString engineName() const override { return QStringLiteral("Windows SAPI 5.4 Local KWS"); }

private:
    void workerLoop();
    static QString normalizeDetectedPhrase(const QString& recognized);

    std::atomic<bool> m_running{false};
    std::atomic<bool> m_stopRequested{false};
    std::atomic<double> m_sensitivity{0.72};
    QStringList m_phrases{QStringLiteral("Hey Devi"), QStringLiteral("Hello Devi"), QStringLiteral("Okay Devi")};

    std::mutex m_queueMutex;
    std::condition_variable m_queueCv;
    std::deque<qint16> m_pcmQueue;
    std::thread m_worker;
};

} // namespace Devi
