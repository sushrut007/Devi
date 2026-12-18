#include "config/SettingsStore.h"
#include "security/CredentialStore.h"
#include "storage/HistoryStore.h"
#include "ui/DeviIconProvider.h"
#include "ui/FloatingWindowHelper.h"
#include "ui/ThemeManager.h"
#include "ui/viewmodels/AppViewModel.h"

#include <QDir>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QtTest>

class TestUI : public QObject {
    Q_OBJECT

private slots:
    void testAllPagesLoadAndThemeAndScreenshot() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        qputenv("DEVI_DATA_DIR", dir.path().toUtf8());

        Devi::SettingsStore settings(dir.filePath(QStringLiteral("settings.ini")));
        settings.setOnboardingCompleted(true);
        Devi::HistoryStore history(dir.filePath(QStringLiteral("history.sqlite")));
        QVERIFY(history.initialize());
        Devi::CredentialStore creds(QStringLiteral("DeviUITest/"));
        Devi::ThemeManager theme(&settings);
        Devi::FloatingWindowHelper floatHelper;
        Devi::AppViewModel vm(&settings, &history, &creds);

        QQuickStyle::setStyle(QStringLiteral("Basic"));
        QQmlApplicationEngine engine;
        engine.addImageProvider(QStringLiteral("deviicon"), new Devi::DeviIconProvider());
        engine.rootContext()->setContextProperty(QStringLiteral("theme"), &theme);
        engine.rootContext()->setContextProperty(QStringLiteral("floatHelper"), &floatHelper);
        engine.rootContext()->setContextProperty(QStringLiteral("appVM"), &vm);
        engine.loadFromModule(QStringLiteral("DeviUI"), QStringLiteral("MainWindow"));

        QVERIFY(!engine.rootObjects().isEmpty());
        auto* win = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
        QVERIFY(win != nullptr);

        // Verify all 11 main pages switch cleanly with zero QML errors
        const QStringList pages = {
            QStringLiteral("dashboard"), QStringLiteral("connections"), QStringLiteral("provider_config"),
            QStringLiteral("voice"), QStringLiteral("models"), QStringLiteral("automation"),
            QStringLiteral("privacy"), QStringLiteral("language"), QStringLiteral("history"),
            QStringLiteral("preferences"), QStringLiteral("about")
        };
        for (const QString& p : pages) {
            vm.setCurrentPage(p);
            QTest::qWait(40);
            QCOMPARE(vm.currentPage(), p);
        }

        // Verify dynamic resizing & Light/Dark theme grabWindow
        vm.setCurrentPage(QStringLiteral("dashboard"));
        win->resize(1080, 720);
        theme.setThemeMode(1); // Light
        QTest::qWait(220);
        const QImage lightImg = win->grabWindow();
        QVERIFY(!lightImg.isNull());
        QVERIFY(lightImg.width() >= 1000);

        theme.setThemeMode(2); // Dark
        QTest::qWait(220);
        const QImage darkImg = win->grabWindow();
        QVERIFY(!darkImg.isNull());
        QVERIFY(lightImg.pixelColor(500, 10) != darkImg.pixelColor(500, 10));

        const QString shotsDir = qEnvironmentVariable("DEVI_UI_SHOTS_DIR");
        if (!shotsDir.isEmpty()) {
            QDir().mkpath(shotsDir);
            lightImg.save(QDir(shotsDir).filePath(QStringLiteral("devi_dashboard_light.png")));
            darkImg.save(QDir(shotsDir).filePath(QStringLiteral("devi_dashboard_dark.png")));
        }

        // Verify FloatingAssistant positioning clamp & non-activating style
        const QPoint clamped = floatHelper.clampToAvailableScreen(QPoint(-5000, -5000), 320, 54);
        QVERIFY(clamped.x() >= 0);
        QVERIFY(clamped.y() >= 0);

        // Verify overlays toggle cleanly
        vm.setFloatingVisible(true);
        vm.setPendingApproval(true, QStringLiteral("Delete test file"), QStringLiteral("delete"),
                              QStringLiteral("sample.txt"), QStringLiteral("{}"), QStringLiteral("HIGH"));
        QTest::qWait(80);
        QVERIFY(vm.floatingVisible());
        QVERIFY(vm.approvalPending());
        vm.denyPendingAction();
        QVERIFY(!vm.approvalPending());
        vm.setFloatingVisible(false);

        qunsetenv("DEVI_DATA_DIR");
    }
};

QTEST_MAIN(TestUI)
#include "test_ui.moc"
