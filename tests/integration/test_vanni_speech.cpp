#include "config/SettingsStore.h"
#include "core/AppPaths.h"
#include "LanguageProcessing/LanguageDetector.h"
#include "LanguageProcessing/OptimizedPostProcessor.h"
#include "Models/VaaniModelCatalog.h"
#include "Models/VaaniModelDownloader.h"
#include "SpeechRecognition/RecognitionSessions.h"
#include "SpeechRecognition/SileroVad.h"
#include "speech/DeviSpeechService.h"

#include <QDir>
#include <QTemporaryDir>
#include <QtTest>

class TestVanniSpeech : public QObject {
    Q_OBJECT

private slots:
    void testModelCatalogAndSileroConstants() {
        const auto offers = Vaani::modelCatalog();
        QVERIFY(offers.size() >= 3);
        const auto def = Vaani::defaultModelOffer();
        QCOMPARE(def.id, QStringLiteral("base-q8"));
        QVERIFY(Vaani::sileroVadFileName().contains(QStringLiteral("silero")));
    }

    void testRecognitionSessionsOwnerIsolation() {
        RecognitionSessions sessions;
        sessions.begin(RecognitionOwner::FloatingBar);
        sessions.noteDispatch();
        sessions.begin(RecognitionOwner::Editor);
        sessions.noteDispatch();

        QCOMPARE(sessions.takeResultOwner(), RecognitionOwner::FloatingBar);
        QCOMPARE(sessions.takeResultOwner(), RecognitionOwner::Editor);

        sessions.begin(RecognitionOwner::Editor);
        sessions.noteDispatch();
        sessions.discardInFlight();
        QCOMPARE(sessions.takeResultOwner(), RecognitionOwner::None);
    }

    void testLanguagePostProcessing() {
        OptimizedPostProcessor post;
        QVERIFY(post.initialize());
        const QString out = post.processFast(QStringLiteral("hello world"), 0.9f);
        QVERIFY(!out.isEmpty());
    }

    void testDeviSpeechServiceGracefulMissingModel() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        qputenv("DEVI_DATA_DIR", dir.path().toUtf8());

        QCOMPARE(QDir::cleanPath(Vaani::modelsRootDirectory()),
                 QDir::cleanPath(Devi::AppPaths::modelsDir()));

        Devi::SettingsStore settings(dir.filePath(QStringLiteral("settings.ini")));
        Devi::DeviSpeechService svc(&settings);
        QVERIFY(!svc.listMicrophones().isEmpty());
        QVERIFY(svc.modelCatalogEntries().size() >= 3);

        svc.initializeAsync();
        QTest::qWait(50);
        QVERIFY(!svc.isReady());

        qunsetenv("DEVI_DATA_DIR");
    }
};

QTEST_MAIN(TestVanniSpeech)
#include "test_vanni_speech.moc"
