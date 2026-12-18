#include "agent/AgentOrchestrator.h"
#include "agent/IntentRouter.h"
#include "ai/AIProviderRegistry.h"
#include "automation/Win32AutomationEngine.h"
#include "config/SettingsStore.h"
#include "screen/ScreenContextService.h"
#include "security/CredentialStore.h"
#include "storage/HistoryStore.h"

#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QtTest>

class MockAgentServer : public QObject {
    Q_OBJECT
public:
    explicit MockAgentServer(QObject* parent = nullptr) : QObject(parent) {
        connect(&m_server, &QTcpServer::newConnection, this, &MockAgentServer::onConn);
    }
    bool start() { return m_server.listen(QHostAddress::LocalHost, 0); }
    QString baseUrl() const { return QStringLiteral("http://127.0.0.1:%1/v1").arg(m_server.serverPort()); }
    int turnCount = 0;

private slots:
    void onConn() {
        while (QTcpSocket* sock = m_server.nextPendingConnection()) {
            connect(sock, &QTcpSocket::readyRead, sock, [this, sock]() {
                const QByteArray buf = sock->property("rx").toByteArray() + sock->readAll();
                sock->setProperty("rx", buf);
                if (!buf.contains("\r\n\r\n")) return;

                ++turnCount;
                QByteArray body;
                if (turnCount == 1) {
                    // Turn 1 proposes a HIGH risk shortcut (Alt+F4) requiring explicit approval
                    body =
                        "data: {\"choices\":[{\"delta\":{\"tool_calls\":[{\"index\":0,\"id\":\"call_1\",\"function\":{\"name\":\"press_shortcut\",\"arguments\":\"{\\\"keys\\\":\\\"Win+D\\\"}\"}}]}}]}\n\n"
                        "data: [DONE]\n\n";
                } else {
                    // Wait action or final completion
                    body =
                        "data: {\"choices\":[{\"delta\":{\"content\":\"Completed safely.\"}}]}\n\n"
                        "data: [DONE]\n\n";
                }
                if (m_forceHighRisk && turnCount == 1) {
                    body =
                        "data: {\"choices\":[{\"delta\":{\"tool_calls\":[{\"index\":0,\"id\":\"call_hr\",\"function\":{\"name\":\"press_shortcut\",\"arguments\":\"{\\\"keys\\\":\\\"Alt+F4\\\"}\"}}]}}]}\n\n"
                        "data: [DONE]\n\n";
                }

                const QByteArray resp =
                    "HTTP/1.1 200 OK\r\n"
                    "Content-Type: text/event-stream\r\n"
                    "Content-Length: " + QByteArray::number(body.size()) + "\r\n"
                    "Connection: close\r\n\r\n" + body;
                sock->write(resp);
                sock->flush();
                sock->disconnectFromHost();
            });
            connect(sock, &QTcpSocket::disconnected, sock, &QObject::deleteLater);
        }
    }

public:
    bool m_forceHighRisk = true;

private:
    QTcpServer m_server;
};

class TestAgentPipeline : public QObject {
    Q_OBJECT

private slots:
    void testDeterministicFastPath() {
        const auto d1 = Devi::IntentRouter::matchFastPath(QStringLiteral("Notepad kholo"));
        QCOMPARE(d1.kind, Devi::DeterministicIntent::Kind::DirectAutomation);
        QCOMPARE(d1.action.type, Devi::ActionType::OpenApplication);

        const auto d2 = Devi::IntentRouter::matchFastPath(QStringLiteral("stop"));
        QCOMPARE(d2.kind, Devi::DeterministicIntent::Kind::EmergencyStop);
    }

    void testHighRiskApprovalDenialBlocksExecution() {
        MockAgentServer server;
        QVERIFY(server.start());

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Devi::SettingsStore settings(dir.filePath(QStringLiteral("settings.ini")));
        settings.setActiveProviderId(QStringLiteral("local"));
        settings.setProviderBaseUrl(QStringLiteral("local"), server.baseUrl());
        settings.setProviderModel(QStringLiteral("local"), QStringLiteral("mock"));
        settings.setApprovalPolicy(Devi::SettingsStore::ApprovalPolicy::AskHighRiskOnly);

        Devi::HistoryStore history(dir.filePath(QStringLiteral("history.sqlite")));
        QVERIFY(history.initialize());
        Devi::CredentialStore creds(QStringLiteral("DeviAgentTest/"));
        Devi::AIProviderRegistry ai(&settings, &creds);
        Devi::ScreenContextService screen(&settings);
        Devi::Win32AutomationEngine autoEng;

        Devi::AgentOrchestrator orch(&settings, &history, &ai, &screen, &autoEng);

        bool sawApproval = false;
        QString finishedReply;
        bool finished = false;
        connect(&orch, &Devi::AgentOrchestrator::approvalRequested, this,
                [&](const QString&, const QString& type, const QString&, const QString&, const QString& risk) {
                    sawApproval = true;
                    QCOMPARE(type, QStringLiteral("press_shortcut"));
                    QCOMPARE(risk, QStringLiteral("HIGH"));
                    orch.resolveApproval(false); // Deny!
                });
        connect(&orch, &Devi::AgentOrchestrator::runFinished, this, [&](const QString& r) {
            finishedReply = r;
            finished = true;
        });

        orch.submitUserCommand(QStringLiteral("Close the window using Alt+F4"));
        QTRY_VERIFY_WITH_TIMEOUT(finished, 4000);
        QVERIFY(sawApproval);
        QVERIFY(finishedReply.contains(QStringLiteral("denied"), Qt::CaseInsensitive));
        QCOMPARE(history.listEntries().size(), 1);
        QCOMPARE(history.listEntries().first().status, QStringLiteral("denied"));
    }
};

QTEST_MAIN(TestAgentPipeline)
#include "test_agent_pipeline.moc"
