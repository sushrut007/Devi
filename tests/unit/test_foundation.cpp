#include "config/SettingsStore.h"
#include "core/AppPaths.h"
#include "logging/DeviLogger.h"
#include "security/CredentialStore.h"
#include "storage/HistoryStore.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

class TestFoundation : public QObject {
    Q_OBJECT

private slots:
    void testLoggerRedaction() {
        const QString raw = QStringLiteral(
            "Authorization: Bearer sk-1234567890abcdef1234567890 x-goog-api-key=AIzaSyAbcDef12345678901234567890 "
            "openrouter=sk-or-v1-abcdefghijklmnopqrstuvwxyz012345");
        const QString redacted = Devi::DeviLogger::redactSecrets(raw);
        QVERIFY(!redacted.contains(QStringLiteral("sk-1234567890")));
        QVERIFY(!redacted.contains(QStringLiteral("AIzaSyAbcDef")));
        QVERIFY(!redacted.contains(QStringLiteral("sk-or-v1-abcdef")));
        QVERIFY(redacted.contains(QStringLiteral("REDACTED")));
    }

    void testSettingsPersistence() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString ini = dir.filePath(QStringLiteral("settings.ini"));

        {
            Devi::SettingsStore s(ini);
            s.setThemeMode(Devi::SettingsStore::ThemeMode::Dark);
            s.setVoiceMode(Devi::SettingsStore::VoiceMode::Dictation);
            s.setWakeWordEnabled(true);
            s.setWakeWordPhrase(QStringLiteral("Okay Devi"));
            s.setCloudVisionAuthorized(true);
            s.setProviderModel(QStringLiteral("gemini"), QStringLiteral("gemini-2.5-pro"));
        }

        Devi::SettingsStore reloaded(ini);
        QCOMPARE(reloaded.themeMode(), Devi::SettingsStore::ThemeMode::Dark);
        QCOMPARE(reloaded.voiceMode(), Devi::SettingsStore::VoiceMode::Dictation);
        QCOMPARE(reloaded.wakeWordEnabled(), true);
        QCOMPARE(reloaded.wakeWordPhrase(), QStringLiteral("Okay Devi"));
        QCOMPARE(reloaded.cloudVisionAuthorized(), true);
        QCOMPARE(reloaded.providerModel(QStringLiteral("gemini")), QStringLiteral("gemini-2.5-pro"));
    }

    void testHistoryStoreCrud() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Devi::HistoryStore store(dir.filePath(QStringLiteral("history.sqlite")));
        QVERIFY(store.initialize());

        Devi::HistoryEntry e1;
        e1.kind = QStringLiteral("ai_command");
        e1.inputText = QStringLiteral("Open Notepad");
        e1.outputText = QStringLiteral("Opened Notepad");
        e1.providerId = QStringLiteral("gemini");
        e1.status = QStringLiteral("ok");
        const qint64 id1 = store.addEntry(e1);
        QVERIFY(id1 > 0);

        Devi::HistoryEntry e2;
        e2.kind = QStringLiteral("dictation");
        e2.inputText = QStringLiteral("Meeting at 10 AM");
        e2.status = QStringLiteral("ok");
        QVERIFY(store.addEntry(e2) > 0);

        QCOMPARE(store.listEntries().size(), 2);
        QCOMPARE(store.listEntries(QStringLiteral("dictation")).size(), 1);
        QCOMPARE(store.listEntries(QStringLiteral("all"), QStringLiteral("Notepad")).size(), 1);
        QVERIFY(store.removeEntry(id1));
        QCOMPARE(store.listEntries().size(), 1);
        QVERIFY(store.clearAll());
        QCOMPARE(store.listEntries().size(), 0);
    }

    void testCredentialStoreRoundTrip() {
        Devi::CredentialStore creds(QStringLiteral("DeviTest/"));
        const QString keyId = QStringLiteral("unit_test_provider");
        const QString secret = QStringLiteral("test-secret-value-987654");

        QVERIFY(creds.setSecret(keyId, secret).isOk());
        QVERIFY(creds.hasSecret(keyId));
        const auto got = creds.getSecret(keyId);
        QVERIFY(got.isOk());
        QCOMPARE(got.value(), secret);

        QVERIFY(creds.removeSecret(keyId).isOk());
        QVERIFY(!creds.hasSecret(keyId));
    }

    void testAppPathsOverride() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        qputenv("DEVI_DATA_DIR", dir.path().toUtf8());
        Devi::AppPaths::ensureDirectoriesExist();
        QVERIFY(QDir(Devi::AppPaths::modelsDir()).exists());
        QVERIFY(QDir(Devi::AppPaths::logsDir()).exists());
        qunsetenv("DEVI_DATA_DIR");
    }
};

QTEST_MAIN(TestFoundation)
#include "test_foundation.moc"
