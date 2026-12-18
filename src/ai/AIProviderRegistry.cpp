#include "ai/AIProviderRegistry.h"

#include "ai/GeminiProvider.h"
#include "ai/OpenAICompatibleProvider.h"

#include <QNetworkAccessManager>

namespace Devi {

AIProviderRegistry::AIProviderRegistry(SettingsStore* settings, CredentialStore* credentials,
                                       QObject* parent)
    : QObject(parent)
    , m_settings(settings)
    , m_credentials(credentials)
    , m_nam(new QNetworkAccessManager(this)) {
    m_providers.insert(QStringLiteral("gemini"), new GeminiProvider(this));
    m_providers.insert(QStringLiteral("openrouter"),
                       new OpenAICompatibleProvider(QStringLiteral("openrouter"),
                                                    QStringLiteral("OpenRouter"), false, true, this));
    m_providers.insert(QStringLiteral("openai"),
                       new OpenAICompatibleProvider(QStringLiteral("openai"),
                                                    QStringLiteral("OpenAI-Compatible"), false, true, this));
    m_providers.insert(QStringLiteral("local"),
                       new OpenAICompatibleProvider(QStringLiteral("local"),
                                                    QStringLiteral("Local LLM (Ollama)"), true, false, this));
}

AIProviderRegistry::~AIProviderRegistry() = default;

IAIProvider* AIProviderRegistry::provider(const QString& providerId) const {
    return m_providers.value(providerId, nullptr);
}

IAIProvider* AIProviderRegistry::activeProvider() const {
    return provider(m_settings->activeProviderId());
}

void AIProviderRegistry::testProviderConnection(
    const QString& providerId,
    std::function<void(bool ok, int latencyMs, const QString& detail)> callback) {
    IAIProvider* p = provider(providerId);
    if (!p) {
        callback(false, 0, QStringLiteral("Unknown provider: %1").arg(providerId));
        return;
    }
    const QString baseUrl = m_settings->providerBaseUrl(providerId);
    const QString model = m_settings->providerModel(providerId);
    const auto keyRes = m_credentials->getSecret(QStringLiteral("provider_%1").arg(providerId));
    const QString apiKey = keyRes.isOk() ? keyRes.value() : QString();
    p->testConnection(m_nam, baseUrl, model, apiKey, m_settings->aiTimeoutSeconds() * 1000, std::move(callback));
}

QString AIProviderRegistry::sendChat(const QString& providerId, AIRequest request,
                                     AIStreamCallbacks callbacks) {
    IAIProvider* p = provider(providerId);
    if (!p) {
        if (callbacks.onError) {
            callbacks.onError(QStringLiteral("UNKNOWN_PROVIDER"),
                              QStringLiteral("Provider not found: %1").arg(providerId));
        }
        return QString();
    }
    if (request.model.isEmpty()) {
        request.model = m_settings->providerModel(providerId);
    }
    if (request.timeoutMs <= 0) {
        request.timeoutMs = m_settings->aiTimeoutSeconds() * 1000;
    }
    const QString baseUrl = m_settings->providerBaseUrl(providerId);
    const auto keyRes = m_credentials->getSecret(QStringLiteral("provider_%1").arg(providerId));
    const QString apiKey = keyRes.isOk() ? keyRes.value() : QString();
    return p->sendChat(m_nam, request, baseUrl, apiKey, std::move(callbacks));
}

void AIProviderRegistry::cancel(const QString& providerId, const QString& requestId) {
    if (IAIProvider* p = provider(providerId)) {
        p->cancel(requestId);
    }
}

} // namespace Devi
