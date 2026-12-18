#include "automation/AutomationAction.h"
#include "automation/RiskClassifier.h"
#include "automation/Win32AutomationEngine.h"

#include <QElapsedTimer>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QWidget>
#include <QtTest>

class TestAutomation : public QObject {
    Q_OBJECT

private slots:
    void testActionSchemaValidation() {
        QVERIFY(!Devi::AutomationAction::parse(QStringLiteral("rm_rf"), {}).isOk());
        QVERIFY(!Devi::AutomationAction::parse(QStringLiteral("open_application"), {}).isOk());

        const auto okApp = Devi::AutomationAction::parse(
            QStringLiteral("open_application"),
            QJsonObject{{QStringLiteral("app"), QStringLiteral("notepad")}});
        QVERIFY(okApp.isOk());
        QCOMPARE(okApp.value().type, Devi::ActionType::OpenApplication);
    }

    void testRiskClassificationAndPolicies() {
        const auto openPad = Devi::AutomationAction::parse(
            QStringLiteral("open_application"),
            QJsonObject{{QStringLiteral("app"), QStringLiteral("notepad")}}).value();
        const auto openPs = Devi::AutomationAction::parse(
            QStringLiteral("open_application"),
            QJsonObject{{QStringLiteral("app"), QStringLiteral("powershell")}}).value();
        const auto clickSend = Devi::AutomationAction::parse(
            QStringLiteral("click_element"),
            QJsonObject{{QStringLiteral("name"), QStringLiteral("Send Email")}}).value();

        const auto rPad = Devi::RiskClassifier::evaluate(openPad, Devi::SettingsStore::ApprovalPolicy::AskHighRiskOnly);
        QCOMPARE(rPad.level, Devi::RiskLevel::Low);
        QVERIFY(!rPad.requiresApproval);

        const auto rPs = Devi::RiskClassifier::evaluate(openPs, Devi::SettingsStore::ApprovalPolicy::AskHighRiskOnly);
        QCOMPARE(rPs.level, Devi::RiskLevel::High);
        QVERIFY(rPs.requiresApproval);

        const auto rSend = Devi::RiskClassifier::evaluate(clickSend, Devi::SettingsStore::ApprovalPolicy::AskHighRiskOnly);
        QCOMPARE(rSend.level, Devi::RiskLevel::High);
        QVERIFY(rSend.requiresApproval);

        const auto rAskAll = Devi::RiskClassifier::evaluate(openPad, Devi::SettingsStore::ApprovalPolicy::AskAll);
        QVERIFY(rAskAll.requiresApproval);
    }

    void testEmergencyStopHaltsWaitQuickly() {
        Devi::Win32AutomationEngine engine;
        const auto waitAct = Devi::AutomationAction::parse(
            QStringLiteral("wait_ms"), QJsonObject{{QStringLiteral("ms"), 5000}}).value();

        QElapsedTimer t;
        t.start();
        bool done = false;
        Devi::AutomationResult res;
        engine.executeAsync(waitAct, 10000, [&](Devi::AutomationResult r) {
            res = std::move(r);
            done = true;
        });

        QTest::qWait(60);
        engine.requestEmergencyStop();
        QTRY_VERIFY_WITH_TIMEOUT(done, 500);
        QVERIFY(res.cancelled);
        QVERIFY(t.elapsed() < 500);
    }

    void testControlledTestWidgetInteraction() {
        QWidget host;
        host.setWindowTitle(QStringLiteral("Devi Automation Test Harness"));
        auto* layout = new QVBoxLayout(&host);
        auto* btn = new QPushButton(QStringLiteral("Harness Trigger"), &host);
        auto* edit = new QLineEdit(&host);
        layout->addWidget(btn);
        layout->addWidget(edit);

        bool clicked = false;
        connect(btn, &QPushButton::clicked, this, [&]() { clicked = true; });
        host.show();
        host.raise();
        host.activateWindow();
        QVERIFY(QTest::qWaitForWindowExposed(&host));
        QTest::qWaitForWindowActive(&host, 1500);
        QTest::qWait(120);

        Devi::Win32AutomationEngine engine;
        const auto clickAct = Devi::AutomationAction::parse(
            QStringLiteral("click_element"),
            QJsonObject{{QStringLiteral("name"), QStringLiteral("Harness Trigger")}}).value();
        bool done = false;
        Devi::AutomationResult res;
        engine.executeAsync(clickAct, 4000, [&](Devi::AutomationResult r) {
            res = std::move(r);
            done = true;
        });
        QTRY_VERIFY_WITH_TIMEOUT(done, 3000);
        QVERIFY(res.ok);
        QTRY_VERIFY_WITH_TIMEOUT(clicked, 1500);
    }
};

QTEST_MAIN(TestAutomation)
#include "test_automation.moc"
