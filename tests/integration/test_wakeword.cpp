#include "wakeword/SapiWakeWordEngine.h"

#include <QElapsedTimer>
#include <QProcess>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QFile>
#include <QtTest>

class TestWakeWord : public QObject {
    Q_OBJECT

private slots:
    void testSapiAvailabilityAndSynthesizedWakeDetection() {
        Devi::SapiWakeWordEngine engine;
        if (!engine.isAvailable()) {
            QSKIP("Windows SAPI InprocRecognizer not available on this host.");
        }

        // Synthesize 16kHz 16-bit mono PCM WAV for "Hey Devi" via Windows SpeechSynthesizer
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString wavPath = dir.filePath(QStringLiteral("hey_devi.wav"));
        const QString psCmd = QStringLiteral(
            "Add-Type -AssemblyName System.Speech; "
            "$s = [System.Speech.Synthesis.SpeechSynthesizer]::new(); "
            "$fmt = [System.Speech.AudioFormat.SpeechAudioFormatInfo]::new(16000, [System.Speech.AudioFormat.AudioBitsPerSample]::Sixteen, [System.Speech.AudioFormat.AudioChannel]::Mono); "
            "$s.SetOutputToWaveFile('%1', $fmt); "
            "$s.Speak('Hey Davy'); "
            "$s.Dispose();")
            .arg(QString(wavPath).replace(QLatin1Char('\''), QLatin1String("''")));

        QProcess proc;
        proc.start(QStringLiteral("powershell.exe"), {QStringLiteral("-NoProfile"), QStringLiteral("-Command"), psCmd});
        QVERIFY(proc.waitForFinished(10000));
        QCOMPARE(proc.exitCode(), 0);

        QFile wav(wavPath);
        QVERIFY(wav.open(QIODevice::ReadOnly));
        const QByteArray bytes = wav.readAll();
        QVERIFY(bytes.size() > 44);

        const int sampleCount = (bytes.size() - 44) / 2;
        QVector<qint16> pcm(sampleCount);
        memcpy(pcm.data(), bytes.constData() + 44, sampleCount * sizeof(qint16));
        // Pad 800ms of trailing silence so SAPI finalizes phrase recognition
        pcm.resize(pcm.size() + 12800, 0);

        QSignalSpy spy(&engine, &Devi::IWakeWordEngine::wakeWordDetected);
        engine.setSensitivity(0.45);
        QVERIFY(engine.start());

        QElapsedTimer t;
        t.start();
        constexpr int kChunk = 1600; // 100ms chunks
        for (int i = 0; i < pcm.size(); i += kChunk) {
            engine.feedAudio(pcm.mid(i, qMin(kChunk, pcm.size() - i)));
            QTest::qWait(15);
        }

        const bool heard = spy.wait(2500) || spy.count() > 0;
        engine.stop();
        qInfo() << "SAPI wake detections:" << spy.count() << "elapsedMs:" << t.elapsed();
        QVERIFY2(heard, "Expected SAPI wake engine to detect synthesized 'Hey Davy' -> 'Hey Devi'");
    }
};

QTEST_MAIN(TestWakeWord)
#include "test_wakeword.moc"
