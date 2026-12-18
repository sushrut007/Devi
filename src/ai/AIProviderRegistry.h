#pragma once

#include "ai/IAIProvider.h"
#include "config/SettingsStore.h"
#include "security/CredentialStore.h"

#include <QHash>
#include <QObject>
#include <memory>

class QNetworkAccessManager;

namespace Devi {

class AIProviderRegistry : public QObject {
    Q_OBJECT
public:
    AIProviderRegistry(SettingsStore* settings, CredentialStore* credentials, QObject* parent = nullptr);
    ~AIProviderRegistry() override;

    IAIProvider* provider(const QString& providerId) const;
    IAIProvider* activeProvider() const;

    void testProviderConnection(const QString& providerId,
                                std::function<void(bool ok, int latencyMs, const QString& detail)> callback);

    QString sendChat(const QString& providerId, AIRequest request, AIStreamCallbacks callbacks);
    void cancel(const QString& providerId, const QString& requestId);

private:
    SettingsStore* m_settings = nullptr;
    CredentialStore* m_credentials = nullptr;
    QNetworkAccessManager* m_nam = nullptr;
    QHash<QString, IAIProvider*> m_providers;
};

} // namespace Devi
