#pragma once

#include "ai/IAIProvider.h"

#include <QHash>

class QNetworkReply;

namespace Devi {

class OpenAICompatibleProvider : public IAIProvider {
    Q_OBJECT
public:
    OpenAICompatibleProvider(QString providerId, QString name, bool localMode,
                             bool needsKey, QObject* parent = nullptr);
    ~OpenAICompatibleProvider() override;

    QString id() const override { return m_id; }
    QString displayName() const override { return m_name; }
    bool isLocal() const override { return m_local; }
    bool requiresApiKey() const override { return m_requiresKey; }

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
        struct PendingCall {
            QString id;
            QString name;
            QString argsBuffer;
        };
        QHash<int, PendingCall> pendingCalls;
        AIUsage usage;
        bool finished = false;
    };

    void processSseLine(ActiveStream& st, const QByteArray& line, const AIStreamCallbacks& cb);
    QVector<AIToolCall> finalizeToolCalls(const ActiveStream& st) const;

    QString m_id;
    QString m_name;
    bool m_local = false;
    bool m_requiresKey = true;
    QHash<QString, ActiveStream*> m_streams;
};

} // namespace Devi
