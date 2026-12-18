# Vanni Speech Engine Integration Analysis

Source inspected: `D:\Work Space\Repo\Vanni` (`https://github.com/sushrut007/Vanni`, commit `7a99abc`).

## 1. Naming & Build Structure
- Repository name: `Vanni`; internal CMake project and class prefixes use **`Vaani`** (`project(Vaani VERSION 0.2.0 LANGUAGES CXX)`).
- C++ Standard: `C++17`, `Qt6 6.5 REQUIRED COMPONENTS Widgets Network`.
- Prebuilt Windows x64 dependencies under `src/third_party/include/`:
  - `whisper.h`, `whisper.lib`, `whisper.dll` (whisper.cpp 1.7.6)
  - `ggml.h`, `ggml-alloc.h`, `ggml-backend.h`, `ggml-cpu.h`, `ggml.lib`, `ggml.dll`, `ggml-base.dll`, `ggml-cpu.dll`
  - `portaudio.h`, `pa_win_wasapi.h`, `pa_win_waveformat.h`, `portaudio_x64.lib`, `portaudio_x64.dll`

## 2. Module-by-Module Reusability Audit

### Reusable Directly (Zero `QtWidgets` Coupling)
| Module | Key Files | Qt Dependencies | Role in Devi |
|---|---|---|---|
| `AudioProcessing` | `audioprocessor.*`, `MicrophoneResolver.*`, `AdaptiveProcessingManager.*`, `AdvancedNoiseReduction.*`, `ProcessingTypes.h`, `FFT.h` | `Qt6::Core` | Single WASAPI mic stream, hot-plug endpoint resolution, `QVector<qint16>` queued frame delivery |
| `SpeechRecognition` | `speechrecognitionmanager.*`, `WhisperRecognizer.*`, `WhisperWorker.*`, `SileroVad.*`, `VoiceActivityDetector.*`, `SpeechSliceAssembler.*`, `HoldUtteranceAssembler.*`, `IRecognizer.h`, `RecognitionSessions.h` | `Qt6::Core`, `Qt6::Gui` (`QGuiApplication`) | Core offline Whisper + built-in Silero VAD (`ggml-silero-v6.2.0.bin`), session owner stamping (`RecognitionOwner`), `CtrlMode::AlwaysDictation` vs `AlwaysCommand` |
| `LanguageProcessing` | `LanguageDetector.*`, `LanguageRules.*`, `AntiRepetitionManager.*`, `OptimizedPostProcessor.*`, `MultilangPostProcessing.*` | `Qt6::Core` | Post-processing, anti-repetition, multilingual rules |
| `Models` | `VaaniModelCatalog.*`, `VaaniModelDownloader.*` | `Qt6::Core`, `Qt6::Network` | Model metadata (`tiny-q8`, `base-q8`, `small-q8`, Silero VAD) and async HTTPS downloading |
| `Input` | `VaaniHotkey.*`, `GlobalPushToTalkMonitor.*`, `HoldToTalkTracker.*`, `HoldReleaseTail.h` | `Qt6::Core`, `Qt6::Gui` | Global hotkey chord parsing, hold-to-talk & double-tap hands-free tracking |
| `Injection` | `ExternalTextInjector.*`, `TypingTargetRules.h` | `Qt6::Gui` (`QGuiApplication::clipboard()` — note: `<QApplication>` include in `.cpp` is unused and trivially removable) | Clipboard backup/restore paste + `SendInput` Unicode keystroke fallback + elevation/password-field safety checks |
| `Utils` (subset) | `UnicodeKeystrokes.*`, `ElevationRule.h`, `LanguageUtils.h`, `WhisperModelPaths.*`, `VaaniLogging.*`, `MicrophoneSelectionRules.h`, `AppSettingsPath.h` | `Qt6::Core` | Shared Win32 keystroke, elevation, and language utilities |

### Excluded from `devi_speech` (Vanni App/UI Specific)
- `src/Core/VaaniCoreController.*` (couples `VaaniListeningPill`, `VaaniOnboardingWizard`, `VaaniSettingsDialog`)
- `src/UI/*`, `src/Settings/VaaniSettingsDialog.*`, `src/Settings/VaaniHotkeyCaptureField.*`, `src/Settings/VaaniSettingsStyle.*`, `src/Tray/*`, `src/Utils/SingleInstanceGuard.*` (couples `QWidget`/`QDialog`), `src/main.cpp`.

## 3. Extraction & Integration Strategy
1. Copy/vendor the non-widget Vanni modules + `src/third_party/include/` into `Devi/third_party/vanni_speech/` as a standalone static CMake library target **`devi_speech`** (`C++17`), keeping `D:\Work Space\Repo\Vanni` completely untouched and unbroken.
2. Cleanly strip the unused `#include <QApplication>` from `ExternalTextInjector.cpp` so `devi_speech` links ONLY `Qt6::Core`, `Qt6::Gui`, `Qt6::Network` (no `Qt6::Widgets` dependency!).
3. Add a lightweight PCM tap hook or signal (`rawAudioFrame(QVector<qint16>)` / observer callback) on `AudioProcessor` / `DeviSpeechService` so Devi's Wake Word engine can consume audio from the **same** WASAPI stream without opening a second PortAudio stream.
4. Resolve speech models in `%LOCALAPPDATA%\Devi\models\<id>\` first, and also detect existing Vanni models under `%LOCALAPPDATA%\Vaani\models\<id>\` (with one-click link/copy/reuse) so existing Vanni users work out-of-the-box!
5. Preserve full MIT copyright/attribution for Vanni (`Vaani`), `whisper.cpp`, `ggml`, `Silero VAD`, and `PortAudio` in `LICENSE`, `DEPENDENCIES.md`, and the About Devi screen.
