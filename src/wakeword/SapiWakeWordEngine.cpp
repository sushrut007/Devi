#include "wakeword/SapiWakeWordEngine.h"

#include "logging/DeviLogger.h"

#ifdef Q_OS_WIN
#include <Windows.h>
#include <mmreg.h>
#include <sapi.h>
#include <sphelper.h>
#endif

#include <QElapsedTimer>
#include <QMetaObject>
#include <algorithm>
#include <cstring>

namespace Devi {

#ifdef Q_OS_WIN
namespace {

// Lightweight COM ISpStreamFormat wrapping our bounded PCM queue for in-process SAPI recognition.
class PcmRingSpStream final : public ISpStreamFormat {
public:
    PcmRingSpStream(std::mutex& mtx, std::condition_variable& cv,
                    std::deque<qint16>& queue, std::atomic<bool>& stopFlag)
        : m_mutex(mtx), m_cv(cv), m_queue(queue), m_stop(stopFlag) {
        m_fmt.wFormatTag = WAVE_FORMAT_PCM;
        m_fmt.nChannels = 1;
        m_fmt.nSamplesPerSec = 16000;
        m_fmt.wBitsPerSample = 16;
        m_fmt.nBlockAlign = 2;
        m_fmt.nAvgBytesPerSec = 32000;
        m_fmt.cbSize = 0;
    }

    // IUnknown
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppvObject) override {
        if (!ppvObject) return E_POINTER;
        if (riid == IID_IUnknown || riid == IID_ISequentialStream ||
            riid == IID_IStream || riid == IID_ISpStreamFormat) {
            *ppvObject = static_cast<ISpStreamFormat*>(this);
            AddRef();
            return S_OK;
        }
        *ppvObject = nullptr;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++m_refCount; }
    ULONG STDMETHODCALLTYPE Release() override {
        const ULONG c = --m_refCount;
        if (c == 0) delete this;
        return c;
    }

    // ISequentialStream
    HRESULT STDMETHODCALLTYPE Read(void* pv, ULONG cb, ULONG* pcbRead) override {
        if (!pv) return E_POINTER;
        if (pcbRead) *pcbRead = 0;
        if (cb == 0) return S_OK;

        const size_t wantedSamples = cb / sizeof(qint16);
        auto* out = static_cast<qint16*>(pv);
        size_t filled = 0;

        while (filled < wantedSamples) {
            if (m_stop.load()) {
                if (pcbRead) *pcbRead = static_cast<ULONG>(filled * sizeof(qint16));
                return filled > 0 ? S_OK : S_FALSE;
            }
            {
                std::unique_lock<std::mutex> lock(m_mutex);
                if (m_queue.empty()) {
                    m_cv.wait_for(lock, std::chrono::milliseconds(20));
                }
                if (!m_queue.empty()) {
                    const size_t take = std::min(wantedSamples - filled, m_queue.size());
                    for (size_t i = 0; i < take; ++i) {
                        out[filled + i] = m_queue.front();
                        m_queue.pop_front();
                    }
                    filled += take;
                } else if (!m_stop.load()) {
                    // Continuous live-mic silence when idle so SAPI never sees premature EOF (*pcbRead < cb).
                    const size_t pad = std::min<size_t>(wantedSamples - filled, 320); // 20ms @ 16kHz
                    std::memset(out + filled, 0, pad * sizeof(qint16));
                    filled += pad;
                }
            }
        }

        if (pcbRead) *pcbRead = static_cast<ULONG>(filled * sizeof(qint16));
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE Write(const void*, ULONG, ULONG*) override { return E_NOTIMPL; }

    // IStream
    HRESULT STDMETHODCALLTYPE Seek(LARGE_INTEGER dlibMove, DWORD dwOrigin, ULARGE_INTEGER* plibNewPosition) override {
        Q_UNUSED(dlibMove)
        Q_UNUSED(dwOrigin)
        if (plibNewPosition) plibNewPosition->QuadPart = 0;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE SetSize(ULARGE_INTEGER) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE CopyTo(IStream*, ULARGE_INTEGER, ULARGE_INTEGER*, ULARGE_INTEGER*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE Commit(DWORD) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE Revert() override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE LockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE UnlockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE Stat(STATSTG* pstatstg, DWORD) override {
        if (!pstatstg) return E_POINTER;
        std::memset(pstatstg, 0, sizeof(STATSTG));
        pstatstg->type = STGTY_STREAM;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE Clone(IStream**) override { return E_NOTIMPL; }

    // ISpStreamFormat
    HRESULT STDMETHODCALLTYPE GetFormat(GUID* pguidFormatId, WAVEFORMATEX** ppCoMemWaveFormatEx) override {
        if (!pguidFormatId || !ppCoMemWaveFormatEx) return E_POINTER;
        *pguidFormatId = SPDFID_WaveFormatEx;
        auto* wf = static_cast<WAVEFORMATEX*>(CoTaskMemAlloc(sizeof(WAVEFORMATEX)));
        if (!wf) return E_OUTOFMEMORY;
        *wf = m_fmt;
        *ppCoMemWaveFormatEx = wf;
        return S_OK;
    }

private:
    ~PcmRingSpStream() = default;
    std::atomic<ULONG> m_refCount{1};
    WAVEFORMATEX m_fmt{};
    std::mutex& m_mutex;
    std::condition_variable& m_cv;
    std::deque<qint16>& m_queue;
    std::atomic<bool>& m_stop;
};

} // namespace
#endif

SapiWakeWordEngine::SapiWakeWordEngine(QObject* parent)
    : IWakeWordEngine(parent) {}

SapiWakeWordEngine::~SapiWakeWordEngine() {
    stop();
}

bool SapiWakeWordEngine::isAvailable() const {
#ifdef Q_OS_WIN
    const HRESULT hrCo = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    ISpRecognizer* reco = nullptr;
    const HRESULT hr = CoCreateInstance(CLSID_SpInprocRecognizer, nullptr, CLSCTX_ALL,
                                        IID_ISpRecognizer, reinterpret_cast<void**>(&reco));
    if (SUCCEEDED(hr) && reco) {
        reco->Release();
    }
    if (SUCCEEDED(hrCo)) CoUninitialize();
    return SUCCEEDED(hr);
#else
    return false;
#endif
}

bool SapiWakeWordEngine::start() {
    if (m_running.load()) return true;
    m_stopRequested.store(false);
    {
        std::lock_guard<std::mutex> lock(m_queueMutex);
        m_pcmQueue.clear();
    }
    m_running.store(true);
    m_worker = std::thread(&SapiWakeWordEngine::workerLoop, this);
    emit statusChanged(QStringLiteral("Listening locally (SAPI)"));
    return true;
}

void SapiWakeWordEngine::stop() {
    if (!m_running.load() && !m_worker.joinable()) return;
    m_stopRequested.store(true);
    m_queueCv.notify_all();
    if (m_worker.joinable()) {
        m_worker.join();
    }
    m_running.store(false);
    emit statusChanged(QStringLiteral("Off"));
}

void SapiWakeWordEngine::setTargetPhrases(const QStringList& phrases) {
    if (!phrases.isEmpty()) {
        m_phrases = phrases;
    }
}

void SapiWakeWordEngine::setSensitivity(double sensitivity) {
    m_sensitivity.store(qBound(0.25, sensitivity, 0.98));
}

void SapiWakeWordEngine::feedAudio(const QVector<qint16>& pcm16k) {
    if (!m_running.load() || pcm16k.isEmpty()) return;
    {
        std::lock_guard<std::mutex> lock(m_queueMutex);
        // Keep bounded ~3s ring buffer to avoid memory growth if worker pauses
        constexpr size_t kMaxSamples = 16000 * 3;
        for (qint16 s : pcm16k) {
            m_pcmQueue.push_back(s);
        }
        while (m_pcmQueue.size() > kMaxSamples) {
            m_pcmQueue.pop_front();
        }
    }
    m_queueCv.notify_one();
}

QString SapiWakeWordEngine::normalizeDetectedPhrase(const QString& recognized) {
    const QString lower = recognized.trimmed().toLower();
    if (lower.contains(QStringLiteral("hello"))) return QStringLiteral("Hello Devi");
    if (lower.contains(QStringLiteral("okay")) || lower.contains(QStringLiteral("ok"))) return QStringLiteral("Okay Devi");
    return QStringLiteral("Hey Devi");
}

void SapiWakeWordEngine::workerLoop() {
#ifdef Q_OS_WIN
    const HRESULT hrCo = CoInitializeEx(nullptr, COINIT_MULTITHREADED);

    ISpRecognizer* reco = nullptr;
    ISpRecoContext* ctx = nullptr;
    ISpRecoGrammar* grammar = nullptr;
    auto* stream = new PcmRingSpStream(m_queueMutex, m_queueCv, m_pcmQueue, m_stopRequested);

    auto cleanup = [&]() {
        if (grammar) grammar->Release();
        if (ctx) ctx->Release();
        if (reco) {
            reco->SetRecoState(SPRST_INACTIVE);
            reco->Release();
        }
        if (stream) stream->Release();
        if (SUCCEEDED(hrCo)) CoUninitialize();
    };

    HRESULT hr = CoCreateInstance(CLSID_SpInprocRecognizer, nullptr, CLSCTX_ALL,
                                  IID_ISpRecognizer, reinterpret_cast<void**>(&reco));
    if (FAILED(hr) || !reco) {
        qCWarning(lcDeviWake) << "SAPI CLSID_SpInprocRecognizer creation failed:" << Qt::hex << hr;
        QMetaObject::invokeMethod(this, [this]() {
            emit statusChanged(QStringLiteral("Wake word unavailable (no SAPI recognizer)"));
        }, Qt::QueuedConnection);
        cleanup();
        return;
    }

    // Prefer US English desktop recognizer if present
    ISpObjectToken* token = nullptr;
    if (SUCCEEDED(SpFindBestToken(SPCAT_RECOGNIZERS, L"Language=409", nullptr, &token)) && token) {
        reco->SetRecognizer(token);
        token->Release();
    }

    hr = reco->SetInput(stream, FALSE);
    if (FAILED(hr)) {
        qCWarning(lcDeviWake) << "SAPI SetInput failed:" << Qt::hex << hr;
        cleanup();
        return;
    }

    hr = reco->CreateRecoContext(&ctx);
    if (FAILED(hr) || !ctx) {
        cleanup();
        return;
    }

    hr = ctx->SetNotifyWin32Event();
    if (SUCCEEDED(hr)) {
        ctx->SetInterest(SPFEI(SPEI_RECOGNITION), SPFEI(SPEI_RECOGNITION));
    }

    hr = ctx->CreateGrammar(1, &grammar);
    if (FAILED(hr) || !grammar) {
        cleanup();
        return;
    }

    SPSTATEHANDLE rootRule = nullptr;
    hr = grammar->GetRule(L"WakePhrase", 0, SPRAF_TopLevel | SPRAF_Active, TRUE, &rootRule);
    if (SUCCEEDED(hr)) {
        const wchar_t* aliases[] = {
            L"hey devi", L"hello devi", L"okay devi",
            L"hey davy", L"hey davey", L"ok devi",
            L"hey debi", L"hello davy", L"okay davy"
        };
        for (const wchar_t* phrase : aliases) {
            grammar->AddWordTransition(rootRule, nullptr, phrase, L" ", SPWT_LEXICAL, 1.0f, nullptr);
        }
        grammar->Commit(0);
        grammar->SetRuleState(nullptr, nullptr, SPRS_ACTIVE);
    }

    reco->SetRecoState(SPRST_ACTIVE_ALWAYS);
    HANDLE hEvent = ctx->GetNotifyEventHandle();
    QElapsedTimer cooldown;
    bool hasTriggered = false;

    while (!m_stopRequested.load()) {
        if (hEvent) {
            WaitForSingleObject(hEvent, 80);
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(80));
        }
        if (m_stopRequested.load()) break;

        SPEVENT ev{};
        while (ctx->GetEvents(1, &ev, nullptr) == S_OK) {
            if (ev.eEventId == SPEI_RECOGNITION && ev.lParam) {
                auto* result = reinterpret_cast<ISpRecoResult*>(ev.lParam);
                SPPHRASE* pPhrase = nullptr;
                if (SUCCEEDED(result->GetPhrase(&pPhrase)) && pPhrase) {
                    const float conf = pPhrase->Rule.SREngineConfidence;
                    wchar_t* text = nullptr;
                    QString heard;
                    if (SUCCEEDED(result->GetText(static_cast<ULONG>(SP_GETWHOLEPHRASE),
                                                  static_cast<ULONG>(SP_GETWHOLEPHRASE), TRUE, &text, nullptr)) && text) {
                        heard = QString::fromWCharArray(text);
                        CoTaskMemFree(text);
                    }
                    CoTaskMemFree(pPhrase);

                    const double minConf = m_sensitivity.load();
                    const double effectiveConf = conf < 0.0f ? 0.75 : static_cast<double>(conf);
                    const bool debounceOk = !hasTriggered || cooldown.elapsed() > 1200;
                    if (!heard.isEmpty() && effectiveConf >= (minConf - 0.20) && debounceOk) {
                        hasTriggered = true;
                        cooldown.restart();
                        const QString canonical = normalizeDetectedPhrase(heard);
                        qCInfo(lcDeviWake) << "Wake word detected:" << heard << "->" << canonical << "conf:" << effectiveConf;
                        QMetaObject::invokeMethod(this, [this, canonical, effectiveConf]() {
                            emit wakeWordDetected(canonical, effectiveConf);
                        }, Qt::QueuedConnection);
                    }
                }
            }
            SpClearEvent(&ev);
        }
    }

    cleanup();
#endif
}

} // namespace Devi
