#include "config/SettingsStore.h"
#include "screen/PrivacyGuard.h"
#include "screen/ScreenContextService.h"
#include "screen/Win32ScreenCapture.h"

#include <QTemporaryDir>
#include <QtTest>

class TestScreenContext : public QObject {
    Q_OBJECT

private slots:
    void testPrivacyGuardRules() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Devi::SettingsStore settings(dir.filePath(QStringLiteral("settings.ini")));
        Devi::PrivacyGuard guard(&settings);

        QString reason;
        QVERIFY(guard.canInspectScreen(QStringLiteral("notepad.exe"), QStringLiteral("Untitled - Notepad"), &reason));
        QVERIFY(!guard.canInspectScreen(QStringLiteral("1password.exe"), QStringLiteral("Vault"), &reason));
        QVERIFY(!guard.canInspectScreen(QStringLiteral("msedge.exe"), QStringLiteral("InPrivate Window"), &reason));

        // Cloud vision requires explicit authorization
        QVERIFY(!guard.canCaptureScreenshot(true, QStringLiteral("notepad.exe"), QStringLiteral("Notes"), &reason));
        // Local LLM vision is allowed when screen awareness is on
        QVERIFY(guard.canCaptureScreenshot(false, QStringLiteral("notepad.exe"), QStringLiteral("Notes"), &reason));

        guard.setPaused(true);
        QVERIFY(!guard.canInspectScreen(QStringLiteral("notepad.exe"), QStringLiteral("Notes"), &reason));
    }

    void testScreenCaptureAndContextAsync() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Devi::SettingsStore settings(dir.filePath(QStringLiteral("settings.ini")));
        settings.setCloudVisionAuthorized(true);

        const QImage img = Devi::Win32ScreenCapture::captureForegroundOrPrimary(QRect(0, 0, 320, 240), 320);
        QVERIFY(!img.isNull());
        const QByteArray jpg = Devi::Win32ScreenCapture::encodeJpeg(img);
        QVERIFY(!jpg.isEmpty());

        Devi::ScreenContextService svc(&settings);
        bool done = false;
        Devi::ScreenSnapshot snap;
        svc.captureContextAsync(true, true, [&](Devi::ScreenSnapshot s) {
            snap = std::move(s);
            done = true;
        });
        QTRY_VERIFY_WITH_TIMEOUT(done, 4000);
        QVERIFY(snap.capturedAtMs > 0);
        QVERIFY(snap.monitorCount >= 1);
    }
};

QTEST_MAIN(TestScreenContext)
#include "test_screen_context.moc"
