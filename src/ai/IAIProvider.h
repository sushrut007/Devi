#pragma once

#include "ai/AITypes.h"

#include <QObject>
#include <QString>
#include <functional>

class QNetworkAccessManager;

namespace Devi {

class IAIProvider : public QObject {
    Q_OBJECT
public:
    explicit IAIProvider(QObject* parent = nullptr) : QObject(parent) {}
    ~IAIProvider() override = default;

    virtual QString id() const = 0;
    virtual QString displayName() const = 0;
    virtual bool isLocal() const = 0;
    virtual bool requiresApiKey() const = 0;

    virtual void testConnection(QNetworkAccessManager* nam, const QString& baseUrl,
                                const QString& model, const QString& apiKey, int timeoutMs,
                                std::function<void(bool ok, int latencyMs, const QString& detail)> callback) = 0;

    virtual QString sendChat(QNetworkAccessManager* nam, const AIRequest& request,
                             const QString& baseUrl, const QString& apiKey,
                             AIStreamCallbacks callbacks) = 0;

    virtual void cancel(const QString& requestId) = 0;
};

} // namespace Devi
