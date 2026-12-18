#include "ai/AIProviderRegistry.h"
#include "config/SettingsStore.h"
#include "security/CredentialStore.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QtTest>

class MockAIServer : public QObject {
    Q_OBJECT
public:
    explicit MockAIServer(QObject* parent = nullptr) : QObject(parent) {
        connect(&m_server, &QTcpServer::newConnection, this, &MockAIServer::onConn);
    }

    bool start() { return m_server.listen(QHostAddress::LocalHost, 0); }
    QString baseUrl() const {
        return QStringLiteral("http://127.0.0.1:%1/v1").arg(m_server.serverPort());
    }
    QString geminiBaseUrl() const {
        return QStringLiteral("http://127.0.0.1:%1/v1beta").arg(m_server.serverPort());
    }
    QString lastRequestPath() const { return m_lastPath; }
    bool sawAuthHeader() const { return m_sawAuth; }
    bool sawGeminiKeyHeader() const { return m_sawGemKey; }

private slots:
    void onConn() {
        while (QTcpSocket* sock = m_server.nextPendingConnection()) {
            connect(sock, &QTcpSocket::readyRead, sock, [this, sock]() {
                QByteArray buf = sock->property("rx").toByteArray() + sock->readAll();
                sock->setProperty("rx", buf);
                const int hdrEnd = buf.indexOf("\r\n\r\n");
                if (hdrEnd < 0) return;

                const QByteArray hdrs = buf.left(hdrEnd);
                const QByteArray lower = hdrs.toLower();
                const QList<QByteArray> lines = hdrs.split('\n');
                if (!lines.isEmpty()) {
                    const QList<QByteArray> parts = lines[0].trimmed().split(' ');
                    if (parts.size() >= 2) m_lastPath = QString::fromLatin1(parts[1]);
                }
                if (lower.contains("authorization: bearer")) m_sawAuth = true;
                if (lower.contains("x-goog-api-key:")) m_sawGemKey = true;

                QByteArray body;
                QByteArray ctype = "application/json";
                if (m_lastPath.endsWith(QStringLiteral("/models"))) {
                    body = R"({"data":[{"id":"test-model"}]})";
                } else if (m_lastPath.contains(QStringLiteral("/chat/completions"))) {
                    ctype = "text/event-stream";
                    body =
                        "data: {\"choices\":[{\"delta\":{\"content\":\"Hello \"}}]}\n\n"
                        "data: {\"choices\":[{\"delta\":{\"content\":\"Devi!\"}}]}\n\n"
                        "data: {\"choices\":[{\"delta\":{\"tool_calls\":[{\"index\":0,\"id\":\"call_1\",\"function\":{\"name\":\"open_application\",\"arguments\":\"{\\\"app\\\":\\\"notepad\\\"}\"}}]}}]}\n\n"
                        "data: [DONE]\n\n";
                } else if (m_lastPath.contains(QStringLiteral(":streamGenerateContent"))) {
                    ctype = "text/event-stream";
                    body =
                        "data: {\"candidates\":[{\"content\":{\"parts\":[{\"text\":\"Gemini OK\"},{\"functionCall\":{\"name\":\"scroll\",\"args\":{\"direction\":\"down\"}}}]}}],\"usageMetadata\":{\"promptTokenCount\":10,\"candidatesTokenCount\":5,\"totalTokenCount\":15}}\n\n";
                }

                const QByteArray resp =
                    "HTTP/1.1 200 OK\r\n"
                    "Content-Type: " + ctype + "\r\n"
                    "Content-Length: " + QByteArray::number(body.size()) + "\r\n"
                    "Connection: close\r\n\r\n" + body;
                sock->write(resp);
                sock->flush();
                sock->disconnectFromHost();
            });
            connect(sock, &QTcpSocket::disconnected, sock, &QObject::deleteLater);
        }
    }

private:
    QTcpServer m_server;
    QString m_lastPath;
    bool m_sawAuth = false;
    bool m_sawGemKey = false;
};

class TestAIProviders : public QObject {
    Q_OBJECT

private slots:
    void testOpenAICompatibleAndGeminiStreamingAndToolCalls() {
        MockAIServer server;
        QVERIFY(server.start());

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Devi::SettingsStore settings(dir.filePath(QStringLiteral("settings.ini")));
        Devi::CredentialStore creds(QStringLiteral("DeviAITest/"));

        creds.setSecret(QStringLiteral("provider_openrouter"), QStringLiteral("sk-or-v1-test1234567890"));
        creds.setSecret(QStringLiteral("provider_gemini"), QStringLiteral("AIzaTestKey123456789012345"));

        settings.setProviderBaseUrl(QStringLiteral("openrouter"), server.baseUrl());
        settings.setProviderModel(QStringLiteral("openrouter"), QStringLiteral("test-model"));
        settings.setProviderBaseUrl(QStringLiteral("gemini"), server.geminiBaseUrl());
        settings.setProviderModel(QStringLiteral("gemini"), QStringLiteral("gemini-2.5-flash"));

        Devi::AIProviderRegistry reg(&settings, &creds);

        // 1. Test Connection
        bool testDone = false;
        bool testOk = false;
        reg.testProviderConnection(QStringLiteral("openrouter"), [&](bool ok, int, const QString&) {
            testOk = ok;
            testDone = true;
        });
        QTRY_VERIFY_WITH_TIMEOUT(testDone, 3000);
        QVERIFY(testOk);
        QVERIFY(server.sawAuthHeader());

        // 2. OpenRouter SSE streaming + tool call accumulation
        Devi::AIRequest req;
        req.messages.push_back({QStringLiteral("user"), QStringLiteral("Open notepad"), {}, {}, {}, {}});
        QString deltas;
        QString full;
        QVector<Devi::AIToolCall> calls;
        bool done = false;
        reg.sendChat(QStringLiteral("openrouter"), req, {
            [&](const QString& d) { deltas += d; },
            [&](const QString& f, const QVector<Devi::AIToolCall>& tc, const Devi::AIUsage&) {
                full = f;
                calls = tc;
                done = true;
            },
            [&](const QString&, const QString& m) { QFAIL(qPrintable(m)); }
        });
        QTRY_VERIFY_WITH_TIMEOUT(done, 3000);
        QCOMPARE(deltas, QStringLiteral("Hello Devi!"));
        QCOMPARE(full, QStringLiteral("Hello Devi!"));
        QCOMPARE(calls.size(), 1);
        QCOMPARE(calls[0].name, QStringLiteral("open_application"));
        QCOMPARE(calls[0].arguments[QStringLiteral("app")].toString(), QStringLiteral("notepad"));

        // 3. Gemini native SSE + functionCall + usage
        done = false;
        full.clear();
        calls.clear();
        Devi::AIUsage usage;
        reg.sendChat(QStringLiteral("gemini"), req, {
            nullptr,
            [&](const QString& f, const QVector<Devi::AIToolCall>& tc, const Devi::AIUsage& u) {
                full = f;
                calls = tc;
                usage = u;
                done = true;
            },
            [&](const QString&, const QString& m) { QFAIL(qPrintable(m)); }
        });
        QTRY_VERIFY_WITH_TIMEOUT(done, 3000);
        QVERIFY(server.sawGeminiKeyHeader());
        QCOMPARE(full, QStringLiteral("Gemini OK"));
        QCOMPARE(calls.size(), 1);
        QCOMPARE(calls[0].name, QStringLiteral("scroll"));
        QCOMPARE(usage.totalTokens, 15);

        // Cleanup test credentials
        creds.removeSecret(QStringLiteral("provider_openrouter"));
        creds.removeSecret(QStringLiteral("provider_gemini"));
    }
};

QTEST_MAIN(TestAIProviders)
#include "test_ai_providers.moc"
