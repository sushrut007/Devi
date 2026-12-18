#include "ai/OpenAICompatibleProvider.h"

#include "logging/DeviLogger.h"

#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QUuid>

namespace Devi {

namespace {
QString normalizeBaseUrl(QString url) {
    while (url.endsWith(QLatin1Char('/'))) {
        url.chop(1);
    }
    return url;
}
} // namespace

OpenAICompatibleProvider::OpenAICompatibleProvider(QString providerId, QString name,
                                                   bool localMode, bool needsKey, QObject* parent)
    : IAIProvider(parent)
    , m_id(std::move(providerId))
    , m_name(std::move(name))
    , m_local(localMode)
    , m_requiresKey(needsKey) {}

OpenAICompatibleProvider::~OpenAICompatibleProvider() {
    const auto keys = m_streams.keys();
    for (const QString& id : keys) {
        cancel(id);
    }
}

void OpenAICompatibleProvider::testConnection(
    QNetworkAccessManager* nam, const QString& baseUrl, const QString& model,
    const QString& apiKey, int timeoutMs,
    std::function<void(bool ok, int latencyMs, const QString& detail)> callback) {
    if (m_requiresKey && apiKey.trimmed().isEmpty()) {
        callback(false, 0, QStringLiteral("API key is required for %1.").arg(m_name));
        return;
    }

    const QString root = normalizeBaseUrl(baseUrl);
    const QUrl url(root.endsWith(QStringLiteral("/v1")) ? root + QStringLiteral("/models")
                                                        : root + QStringLiteral("/v1/models"));
    QNetworkRequest req(url);
    if (!apiKey.trimmed().isEmpty()) {
        req.setRawHeader("Authorization", QByteArray("Bearer ") + apiKey.trimmed().toUtf8());
    }
    if (m_id == QLatin1String("openrouter")) {
        req.setRawHeader("HTTP-Referer", "https://github.com/sushrut007/Devi");
        req.setRawHeader("X-Title", "Devi Desktop Assistant");
    }

    auto* timer = new QElapsedTimer();
    timer->start();
    QNetworkReply* reply = nam->get(req);

    auto* timeout = new QTimer(reply);
    timeout->setSingleShot(true);
    timeout->setInterval(qMax(3000, timeoutMs));
    connect(timeout, &QTimer::timeout, reply, &QNetworkReply::abort);
    timeout->start();

    connect(reply, &QNetworkReply::finished, this, [reply, timer, model, callback]() {
        const int elapsed = static_cast<int>(timer->elapsed());
        delete timer;
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray body = reply->readAll();
        const auto err = reply->error();
        const QString errStr = reply->errorString();
        reply->deleteLater();

        if (err != QNetworkReply::NoError || status < 200 || status >= 300) {
            const QString msg = body.isEmpty()
                ? QStringLiteral("HTTP %1: %2").arg(status).arg(errStr)
                : DeviLogger::redactSecrets(QString::fromUtf8(body.left(300)));
            callback(false, elapsed, msg);
            return;
        }
        callback(true, elapsed, QStringLiteral("Connected (%1 ms) — model: %2").arg(elapsed).arg(model));
    });
}

QString OpenAICompatibleProvider::sendChat(QNetworkAccessManager* nam, const AIRequest& request,
                                           const QString& baseUrl, const QString& apiKey,
                                           AIStreamCallbacks callbacks) {
    const QString reqId = QUuid::createUuid().toString(QUuid::Id128);
    if (m_requiresKey && apiKey.trimmed().isEmpty()) {
        if (callbacks.onError) {
            callbacks.onError(QStringLiteral("NO_API_KEY"),
                              QStringLiteral("API key missing for %1.").arg(m_name));
        }
        return reqId;
    }

    const QString root = normalizeBaseUrl(baseUrl);
    const QString endpoint = root.endsWith(QStringLiteral("/chat/completions"))
        ? root
        : (root.endsWith(QStringLiteral("/v1")) ? root + QStringLiteral("/chat/completions")
                                                : root + QStringLiteral("/v1/chat/completions"));

    QJsonArray msgs;
    for (const auto& m : request.messages) {
        QJsonObject obj;
        obj[QStringLiteral("role")] = m.role;
        if (m.role == QLatin1String("tool")) {
            obj[QStringLiteral("tool_call_id")] = m.toolCallId;
            obj[QStringLiteral("content")] = m.text;
        } else if (!m.imageJpeg.isEmpty()) {
            QJsonArray parts;
            parts.push_back(QJsonObject{{QStringLiteral("type"), QStringLiteral("text")},
                                        {QStringLiteral("text"), m.text}});
            const QString dataUrl = QStringLiteral("data:image/jpeg;base64,") +
                                    QString::fromLatin1(m.imageJpeg.toBase64());
            parts.push_back(QJsonObject{
                {QStringLiteral("type"), QStringLiteral("image_url")},
                {QStringLiteral("image_url"), QJsonObject{{QStringLiteral("url"), dataUrl}}}
            });
            obj[QStringLiteral("content")] = parts;
        } else {
            obj[QStringLiteral("content")] = m.text;
        }
        if (!m.toolCalls.isEmpty()) {
            QJsonArray tcArr;
            for (const auto& tc : m.toolCalls) {
                tcArr.push_back(QJsonObject{
                    {QStringLiteral("id"), tc.id},
                    {QStringLiteral("type"), QStringLiteral("function")},
                    {QStringLiteral("function"), QJsonObject{
                        {QStringLiteral("name"), tc.name},
                        {QStringLiteral("arguments"), QString::fromUtf8(QJsonDocument(tc.arguments).toJson(QJsonDocument::Compact))}
                    }}
                });
            }
            obj[QStringLiteral("tool_calls")] = tcArr;
        }
        msgs.push_back(obj);
    }

    QJsonObject payload;
    payload[QStringLiteral("model")] = request.model;
    payload[QStringLiteral("messages")] = msgs;
    payload[QStringLiteral("temperature")] = request.temperature;
    payload[QStringLiteral("stream")] = true;

    if (!request.tools.isEmpty()) {
        QJsonArray toolsArr;
        for (const auto& t : request.tools) {
            toolsArr.push_back(QJsonObject{
                {QStringLiteral("type"), QStringLiteral("function")},
                {QStringLiteral("function"), QJsonObject{
                    {QStringLiteral("name"), t.name},
                    {QStringLiteral("description"), t.description},
                    {QStringLiteral("parameters"), t.parametersSchema}
                }}
            });
        }
        payload[QStringLiteral("tools")] = toolsArr;
    }

    QNetworkRequest req{QUrl(endpoint)};
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    if (!apiKey.trimmed().isEmpty()) {
        req.setRawHeader("Authorization", QByteArray("Bearer ") + apiKey.trimmed().toUtf8());
    }
    if (m_id == QLatin1String("openrouter")) {
        req.setRawHeader("HTTP-Referer", "https://github.com/sushrut007/Devi");
        req.setRawHeader("X-Title", "Devi Desktop Assistant");
    }

    auto* st = new ActiveStream();
    st->reply = nam->post(req, QJsonDocument(payload).toJson(QJsonDocument::Compact));
    m_streams.insert(reqId, st);

    auto* timeout = new QTimer(st->reply);
    timeout->setSingleShot(true);
    timeout->setInterval(qMax(5000, request.timeoutMs));
    connect(timeout, &QTimer::timeout, this, [this, reqId]() {
        if (auto* active = m_streams.value(reqId, nullptr)) {
            if (active->reply) active->reply->abort();
        }
    });
    timeout->start();

    connect(st->reply, &QNetworkReply::readyRead, this, [this, reqId, callbacks]() {
        auto* active = m_streams.value(reqId, nullptr);
        if (!active || !active->reply) return;
        active->sseBuffer.append(active->reply->readAll());
        while (true) {
            const int nl = active->sseBuffer.indexOf('\n');
            if (nl < 0) break;
            QByteArray line = active->sseBuffer.left(nl).trimmed();
            active->sseBuffer.remove(0, nl + 1);
            if (!line.isEmpty()) {
                processSseLine(*active, line, callbacks);
            }
        }
    });

    connect(st->reply, &QNetworkReply::finished, this, [this, reqId, callbacks]() {
        auto* active = m_streams.take(reqId);
        if (!active) return;

        const QNetworkReply::NetworkError netErr = active->reply->error();
        const int httpStatus = active->reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray rem = active->reply->readAll();
        const QString errStr = active->reply->errorString();
        active->reply->deleteLater();

        if (!rem.isEmpty()) {
            active->sseBuffer.append(rem);
            for (const QByteArray& rawLine : active->sseBuffer.split('\n')) {
                const QByteArray line = rawLine.trimmed();
                if (!line.isEmpty()) processSseLine(*active, line, callbacks);
            }
        }

        if (netErr != QNetworkReply::NoError && !active->finished) {
            const QString msg = active->sseBuffer.isEmpty()
                ? QStringLiteral("HTTP %1: %2").arg(httpStatus).arg(errStr)
                : DeviLogger::redactSecrets(QString::fromUtf8(active->sseBuffer.left(400)));
            if (callbacks.onError) {
                callbacks.onError(netErr == QNetworkReply::OperationCanceledError
                                      ? QStringLiteral("CANCELLED")
                                      : QStringLiteral("HTTP_ERROR"),
                                  msg);
            }
            delete active;
            return;
        }

        if (callbacks.onComplete) {
            callbacks.onComplete(active->fullText, finalizeToolCalls(*active), active->usage);
        }
        delete active;
    });

    return reqId;
}

void OpenAICompatibleProvider::processSseLine(ActiveStream& st, const QByteArray& line,
                                              const AIStreamCallbacks& cb) {
    if (!line.startsWith("data:")) return;
    const QByteArray payload = line.mid(5).trimmed();
    if (payload == "[DONE]") {
        st.finished = true;
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(payload);
    if (!doc.isObject()) return;
    const QJsonObject root = doc.object();

    if (root.contains(QStringLiteral("usage")) && root[QStringLiteral("usage")].isObject()) {
        const QJsonObject u = root[QStringLiteral("usage")].toObject();
        st.usage.promptTokens = u[QStringLiteral("prompt_tokens")].toInt();
        st.usage.completionTokens = u[QStringLiteral("completion_tokens")].toInt();
        st.usage.totalTokens = u[QStringLiteral("total_tokens")].toInt();
    }

    const QJsonArray choices = root[QStringLiteral("choices")].toArray();
    if (choices.isEmpty()) return;
    const QJsonObject delta = choices[0].toObject()[QStringLiteral("delta")].toObject();

    const QString text = delta[QStringLiteral("content")].toString();
    if (!text.isEmpty()) {
        st.fullText += text;
        if (cb.onDelta) cb.onDelta(text);
    }

    const QJsonArray tcDeltas = delta[QStringLiteral("tool_calls")].toArray();
    for (const auto& item : tcDeltas) {
        const QJsonObject tcObj = item.toObject();
        const int idx = tcObj[QStringLiteral("index")].toInt(0);
        auto& pending = st.pendingCalls[idx];
        if (tcObj.contains(QStringLiteral("id"))) {
            pending.id = tcObj[QStringLiteral("id")].toString();
        }
        const QJsonObject fn = tcObj[QStringLiteral("function")].toObject();
        if (fn.contains(QStringLiteral("name"))) {
            pending.name += fn[QStringLiteral("name")].toString();
        }
        if (fn.contains(QStringLiteral("arguments"))) {
            pending.argsBuffer += fn[QStringLiteral("arguments")].toString();
        }
    }
}

QVector<AIToolCall> OpenAICompatibleProvider::finalizeToolCalls(const ActiveStream& st) const {
    QVector<AIToolCall> out;
    auto keys = st.pendingCalls.keys();
    std::sort(keys.begin(), keys.end());
    for (int k : keys) {
        const auto& p = st.pendingCalls[k];
        AIToolCall tc;
        tc.id = p.id.isEmpty() ? QStringLiteral("call_%1").arg(k) : p.id;
        tc.name = p.name;
        const QJsonDocument argsDoc = QJsonDocument::fromJson(p.argsBuffer.toUtf8());
        if (argsDoc.isObject()) {
            tc.arguments = argsDoc.object();
        }
        out.push_back(std::move(tc));
    }
    return out;
}

void OpenAICompatibleProvider::cancel(const QString& requestId) {
    if (auto* st = m_streams.value(requestId, nullptr)) {
        if (st->reply) {
            st->reply->abort();
        }
    }
}

} // namespace Devi
