#pragma once

#include "ai/IAIProvider.h"

#include <QHash>

class QNetworkReply;

namespace Devi {

class GeminiProvider : public IAIProvider {
    Q_OBJECT
public:
    explicit GeminiProvider(QObject* parent = nullptr);
    ~GeminiProvider() override;

    QString id() const override { return QStringLiteral("gemini"); }
    QString displayName() const override { return QStringLiteral("Google Gemini"); }
    bool isLocal() const override { return false; }
    bool requiresApiKey() const override { return true; }

    void testConnection(QNetworkAccessManager* nam, const QString& baseUrl,
                        const QString& model, const QString& apiKey, int timeoutMs,
                        std::function<void(bool ok, int latencyMs, const QString& detail)> callback) override;

    QString sendChat(QNetworkAccessManager* nam, const AIRequest& request,
                     const QString& baseUrl, const QString& apiKey,
                     AIStreamCallbacks callbacks) override;

    void cancel(const QString& requestId) override;

private:
    struct ActiveStream {
        QNetworkReply* reply = nullptr;
        QByteArray sseBuffer;
        QString fullText;
        QVector<AIToolCall> toolCalls;
        AIUsage usage;
    };

    void processSseLine(ActiveStream& st, const QByteArray& line, const AIStreamCallbacks& cb);
    QHash<QString, ActiveStream*> m_streams;
};

} // namespace Devi
