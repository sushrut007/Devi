#pragma once

#include <QObject>
#include <QStringList>
#include <QVector>

namespace Devi {

class IWakeWordEngine : public QObject {
    Q_OBJECT
public:
    explicit IWakeWordEngine(QObject* parent = nullptr) : QObject(parent) {}
    ~IWakeWordEngine() override = default;

    virtual bool isAvailable() const = 0;
    virtual bool start() = 0;
    virtual void stop() = 0;
    virtual bool isRunning() const = 0;

    virtual void setTargetPhrases(const QStringList& phrases) = 0;
    virtual void setSensitivity(double sensitivity) = 0;
    virtual void feedAudio(const QVector<qint16>& pcm16k) = 0;

    virtual QString engineName() const = 0;

signals:
    void wakeWordDetected(const QString& phrase, double confidence);
    void statusChanged(const QString& status);
};

} // namespace Devi
