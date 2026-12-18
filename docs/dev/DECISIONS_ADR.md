# Architecture Decision Records (ADRs)

## ADR-001: UI Framework — Qt Quick (QML) + `QApplication` + `QSystemTrayIcon`
- **Status:** Accepted (Phase 3)
- **Context:** Devi needs a polished modern interface with smooth transitions, animated live audio wave visualizers, frameless rounded floating toolbar, responsive high-DPI layouts, Light/Dark/System themes, and reliable Windows System Tray integration. Phase 1 verified Qt 6.8.3 has `Qt6Quick`, `Qt6QuickControls2`, `Qt6QuickLayouts`, `Qt6QuickDialogs2`, `Qt6QuickEffectsPrivate`, `Qt6Svg`, and `Qt6Widgets`.
- **Decision:** Build the entire UI in **Qt Quick / QML (`QtQuick.Controls` Basic/Fusion customized with Devi design tokens)** hosted inside a **`QApplication`** entry point so **`QSystemTrayIcon`** (`Qt6::Widgets`) works reliably on Windows without experimental tray plugins. Expose clean C++ `QObject` ViewModels (`Q_PROPERTY` / `Q_INVOKABLE` / signals) to QML.
- **Consequences:** Smooth 60 FPS QML animations, clean MVVM separation between C++ backend and QML presentation, easy `QQuickWindow::grabWindow()` visual screenshot testing.

## ADR-002: C++ Language Standards
- **Status:** Accepted (Phase 3)
- **Decision:** Use **C++20** (`/std:c++20`) for all Devi application/core/agent/AI/screen/automation targets, and **C++17** (`/std:c++17`) for the extracted `devi_speech` static library (`third_party/vanni_speech`) to guarantee zero-friction compatibility with Vanni's existing C++17 codebase and `whisper.h`/`portaudio.h`.

## ADR-003: Vanni Speech Engine Extraction (`devi_speech`)
- **Status:** Accepted (Phase 3)
- **Decision:** Extract Vanni's non-widget modules into `third_party/vanni_speech` (`devi_speech` static lib) rather than spawning `Vaani.exe` or rewriting Whisper/PortAudio integration. Remove only the unused `#include <QApplication>` in `ExternalTextInjector.cpp` and keep `D:\Work Space\Repo\Vanni` untouched.

## ADR-004: Wake Word Architecture (SAPI 5 In-Process Primary + VAD-Gated Whisper Fallback)
- **Status:** Accepted (Phase 3, subject to Phase 8 benchmark verification)
- **Context:** Phase 1 verified Windows 11 includes native `MS-1033-80-DESK` (`en-US`) SAPI recognizer. External PowerShell child processes add startup latency and IPC fragility; continuous Whisper polling wastes CPU.
- **Decision:** Define `IWakeWordEngine`. Implement **primary `SapiWakeWordEngine`** using in-process COM `CLSID_SpInprocRecognizer` + `ISpStream` fed from `AudioProcessor`'s single 16 kHz PCM stream with a restricted grammar (`"Hey Devi"`, `"Hello Devi"`, `"Okay Devi"` + phonetic aliases). Implement **fallback `VadWhisperWakeWordEngine`** (only runs tiny/base decode on short RMS+Silero-VAD speech bursts) when SAPI `en-US` is absent on a user's machine.

## ADR-005: Dependency Minimalism & Packaging
- **Status:** Accepted (Phase 3)
- **Decision:** Avoid unnecessary external vcpkg dependencies. Use `Qt6::Network` + `Qt6::Core` JSON (`QJsonDocument`/`QJsonObject`) for AI APIs, `Qt6::Sql` (`QSQLITE`) for history, native Win32/COM SDK (`UIAutomation`, `DXGI`, `WinCred`, `SAPI`) for OS integration, and Vanni's bundled `whisper`/`ggml`/`portaudio` binaries. Package Windows portable `.zip` via `windeployqt` and Windows Installer via Inno Setup 6 (`JRSoftware.InnoSetup`).

## ADR-006: Credential Storage & Privacy Gates
- **Status:** Accepted (Phase 3)
- **Decision:** Store AI provider API keys in Windows Credential Manager (`CredWriteW` / `CredReadW` / `CredDeleteW`) under `Devi/<providerId>`. Enforce `PrivacyGuard` checks before any UIA read or screenshot capture, strip `IsPassword` elements, and require explicit authorization before sending screenshots to external cloud providers.
