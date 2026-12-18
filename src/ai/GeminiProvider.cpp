#include "ai/GeminiProvider.h"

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
QString normalizeGeminiBase(QString base) {
    while (base.endsWith(QLatin1Char('/'))) base.chop(1);
    return base;
}
} // namespace

GeminiProvider::GeminiProvider(QObject* parent) : IAIProvider(parent) {}

GeminiProvider::~GeminiProvider() {
    for (const QString& id : m_streams.keys()) {
        cancel(id);
    }
}

void GeminiProvider::testConnection(
    QNetworkAccessManager* nam, const QString& baseUrl, const QString& model,
    const QString& apiKey, int timeoutMs,
    std::function<void(bool ok, int latencyMs, const QString& detail)> callback) {
    if (apiKey.trimmed().isEmpty()) {
        callback(false, 0, QStringLiteral("Google Gemini API key is required."));
        return;
    }

    const QString url = normalizeGeminiBase(baseUrl) + QStringLiteral("/models");
    QNetworkRequest req{QUrl(url)};
    req.setRawHeader("x-goog-api-key", apiKey.trimmed().toUtf8());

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
        callback(true, elapsed, QStringLiteral("Gemini connected (%1 ms) — model: %2").arg(elapsed).arg(model));
    });
}

QString GeminiProvider::sendChat(QNetworkAccessManager* nam, const AIRequest& request,
                                 const QString& baseUrl, const QString& apiKey,
                                 AIStreamCallbacks callbacks) {
    const QString reqId = QUuid::createUuid().toString(QUuid::Id128);
    if (apiKey.trimmed().isEmpty()) {
        if (callbacks.onError) {
            callbacks.onError(QStringLiteral("NO_API_KEY"), QStringLiteral("Gemini API key missing."));
        }
        return reqId;
    }

    const QString endpoint = QStringLiteral("%1/models/%2:streamGenerateContent?alt=sse")
                                 .arg(normalizeGeminiBase(baseUrl), request.model);

    QJsonObject payload;
    QJsonArray contents;
    QStringList sysTexts;

    for (const auto& m : request.messages) {
        if (m.role == QLatin1String("system")) {
            sysTexts.push_back(m.text);
            continue;
        }
        QJsonArray parts;
        if (!m.text.isEmpty() && m.role != QLatin1String("tool")) {
            parts.push_back(QJsonObject{{QStringLiteral("text"), m.text}});
        }
        if (!m.imageJpeg.isEmpty()) {
            parts.push_back(QJsonObject{
                {QStringLiteral("inlineData"), QJsonObject{
                    {QStringLiteral("mimeType"), QStringLiteral("image/jpeg")},
                    {QStringLiteral("data"), QString::fromLatin1(m.imageJpeg.toBase64())}
                }}
            });
        }
        for (const auto& tc : m.toolCalls) {
            parts.push_back(QJsonObject{
                {QStringLiteral("functionCall"), QJsonObject{
                    {QStringLiteral("name"), tc.name},
                    {QStringLiteral("args"), tc.arguments}
                }}
            });
        }
        if (m.role == QLatin1String("tool")) {
            const QJsonDocument respDoc = QJsonDocument::fromJson(m.text.toUtf8());
            const QJsonObject respObj = respDoc.isObject()
                ? respDoc.object()
                : QJsonObject{{QStringLiteral("result"), m.text}};
            parts.push_back(QJsonObject{
                {QStringLiteral("functionResponse"), QJsonObject{
                    {QStringLiteral("name"), m.toolName},
                    {QStringLiteral("response"), respObj}
                }}
            });
        }

        const QString gemRole = (m.role == QLatin1String("assistant"))
            ? QStringLiteral("model")
            : QStringLiteral("user");
        contents.push_back(QJsonObject{{QStringLiteral("role"), gemRole}, {QStringLiteral("parts"), parts}});
    }

    if (!sysTexts.isEmpty()) {
        payload[QStringLiteral("systemInstruction")] = QJsonObject{
            {QStringLiteral("parts"), QJsonArray{QJsonObject{{QStringLiteral("text"), sysTexts.join(QStringLiteral("\n"))}}}}
        };
    }
    payload[QStringLiteral("contents")] = contents;
    payload[QStringLiteral("generationConfig")] = QJsonObject{{QStringLiteral("temperature"), request.temperature}};

    if (!request.tools.isEmpty()) {
        QJsonArray decls;
        for (const auto& t : request.tools) {
            decls.push_back(QJsonObject{
                {QStringLiteral("name"), t.name},
                {QStringLiteral("description"), t.description},
                {QStringLiteral("parameters"), t.parametersSchema}
            });
        }
        payload[QStringLiteral("tools")] = QJsonArray{QJsonObject{{QStringLiteral("functionDeclarations"), decls}}};
    }

    QNetworkRequest req{QUrl(endpoint)};
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    req.setRawHeader("x-goog-api-key", apiKey.trimmed().toUtf8());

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
            const QByteArray line = active->sseBuffer.left(nl).trimmed();
            active->sseBuffer.remove(0, nl + 1);
            if (!line.isEmpty()) processSseLine(*active, line, callbacks);
        }
    });

    connect(st->reply, &QNetworkReply::finished, this, [this, reqId, callbacks]() {
        auto* active = m_streams.take(reqId);
        if (!active) return;

        const auto netErr = active->reply->error();
        const int httpStatus = active->reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray rem = active->reply->readAll();
        const QString errStr = active->reply->errorString();
        active->reply->deleteLater();

        if (!rem.isEmpty()) {
            active->sseBuffer.append(rem);
            for (const QByteArray& raw : active->sseBuffer.split('\n')) {
                const QByteArray line = raw.trimmed();
                if (!line.isEmpty()) processSseLine(*active, line, callbacks);
            }
        }

        if (netErr != QNetworkReply::NoError) {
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
            callbacks.onComplete(active->fullText, active->toolCalls, active->usage);
        }
        delete active;
    });

    return reqId;
}

void GeminiProvider::processSseLine(ActiveStream& st, const QByteArray& line, const AIStreamCallbacks& cb) {
    if (!line.startsWith("data:")) return;
    const QByteArray payload = line.mid(5).trimmed();
    const QJsonDocument doc = QJsonDocument::fromJson(payload);
    if (!doc.isObject()) return;
    const QJsonObject root = doc.object();

    if (root.contains(QStringLiteral("usageMetadata"))) {
        const QJsonObject u = root[QStringLiteral("usageMetadata")].toObject();
        st.usage.promptTokens = u[QStringLiteral("promptTokenCount")].toInt();
        st.usage.completionTokens = u[QStringLiteral("candidatesTokenCount")].toInt();
        st.usage.totalTokens = u[QStringLiteral("totalTokenCount")].toInt();
    }

    const QJsonArray cands = root[QStringLiteral("candidates")].toArray();
    if (cands.isEmpty()) return;
    const QJsonArray parts = cands[0].toObject()[QStringLiteral("content")].toObject()[QStringLiteral("parts")].toArray();
    for (const auto& pVal : parts) {
        const QJsonObject p = pVal.toObject();
        if (p.contains(QStringLiteral("text"))) {
            const QString t = p[QStringLiteral("text")].toString();
            if (!t.isEmpty()) {
                st.fullText += t;
                if (cb.onDelta) cb.onDelta(t);
            }
        }
        if (p.contains(QStringLiteral("functionCall"))) {
            const QJsonObject fc = p[QStringLiteral("functionCall")].toObject();
            AIToolCall tc;
            tc.id = QStringLiteral("gem_call_%1").arg(st.toolCalls.size() + 1);
            tc.name = fc[QStringLiteral("name")].toString();
            tc.arguments = fc[QStringLiteral("args")].toObject();
            st.toolCalls.push_back(std::move(tc));
        }
    }
}

void GeminiProvider::cancel(const QString& requestId) {
    if (auto* st = m_streams.value(requestId, nullptr)) {
        if (st->reply) st->reply->abort();
    }
}

} // namespace Devi
