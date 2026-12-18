# Devi Build Verification Log

All CMake configure, compile, and deployment runs are recorded here with exact commands and observed outcomes.

---
*(Ready for Phase 4/5 builds)*

## Phase 5 — Qt/C++ Application Foundation (2026-12-18)
- Command: `& "d:\Work Space\Repo\Devi\scripts\run_build.ps1" -Config Debug -Test -Clean`
- Outcome: **PASS** (0 errors, 0 warnings; `Devi.exe` & `test_foundation.exe` linked cleanly).
- Note: Renamed root `VERSION` -> `VERSION.txt` to prevent case-insensitive collision with C++20 `<version>`; switched QML loading to `engine.loadFromModule("DeviUI", "MainWindow")` with `QTP0001`/`QTP0004` `NEW`.
- Smoke check: `Devi.exe --smoke-exit` exited `0`; `devi.log` recorded clean start and shutdown.

## Phase 6 — Complete UI Shell & Visual Verification (2026-12-18)
- Command: `scripts\run_build.ps1 -Config Debug -Test`
- Outcome: **PASS** (0 errors, all 15 QML views & components AOT-compiled cleanly via `qmlcachegen`).
- Visual audit: Inspected `devi_dashboard_light.png` and `devi_dashboard_dark.png`; caught and fixed disabled primary button contrast in `DeviButton.qml`.

## Phases 7 & 8 — Vanni Speech Extraction & SAPI Wake Word (2026-12-18)
- Extracted Vanni non-widget speech modules (`AudioProcessing`, `SpeechRecognition`, `LanguageProcessing`, `Models`, `Injection`, `Input`, `Utils`) into `third_party/vanni_speech` (`devi_speech`, C++17, zero `QtWidgets`).
- Built `devi_voice` (`DeviSpeechService`, `SapiWakeWordEngine`, `WakeWordManager`) sharing `AudioProcessor`'s single WASAPI input stream.
- Command: `scripts\run_build.ps1 -Config Debug -Test` -> **PASS** (0 errors; speech DLLs copied post-build).

## Phases 9 & 10 — AI Providers & Screen Understanding (2026-12-18)
- Implemented `devi_ai` (`IAIProvider`, `OpenAICompatibleProvider` for OpenAI/OpenRouter/Local Ollama, `GeminiProvider`, `AIProviderRegistry` with reused `QNetworkAccessManager`).
- Implemented `devi_screen` (`Win32UIAInspector` COM STA, `Win32ScreenCapture`, `PrivacyGuard`, `ScreenContextService`).
- Command: `scripts\run_build.ps1 -Config Debug -Test` -> **PASS** (`6/6` suites).

## Phases 11 & 12 — Desktop Automation Engine & AI Agent Pipeline (2026-12-18)
- Implemented `devi_automation` (`AutomationAction` schema/validator, `RiskClassifier`, `Win32AutomationEngine` with UIA/SendInput & atomic `EmergencyStop`).
- Implemented `devi_agent` (`ToolRegistry`, `IntentRouter` deterministic fast-path, `AgentOrchestrator` multi-step loop + approval suspension).
- Command: `scripts\run_build.ps1 -Config Debug -Test` -> **PASS** (`8/8` suites).

## Phases 13 & 14 — Floating Assistant & Settings Polish (2026-12-18)
- Added `GlobalHotkeyManager` (`RegisterHotKey` for `Ctrl+Space` & `Ctrl+Shift+Escape` with OS conflict reporting) and `FloatingWindowHelper` (`WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW`, multi-monitor clamping, persistent position).
- Added close-to-tray, automatic Whisper model reload on model switch, and mic combo sync.
- Command: `scripts\run_build.ps1 -Config Debug -Test` -> **PASS** (`8/8` suites).

## Phases 15, 16 & 17 — Full Test Suite & System Optimization (2026-12-18)
- Fixed empty SVG icon warning in `DeviIcon.qml` and OS shortcut conflict (`Ctrl+Shift+Escape` -> `Ctrl+Alt+X`, `Ctrl+Space` -> `Ctrl+Alt+Space`).
- Verified Debug build (`0` errors) + `8/8` CTest suites + clean `devi.log` (0 warnings).
- Debug idle measurements (`run_system_verify.ps1`): `62.5 MB` private memory, `0%` idle CPU (2s window), `~1.6s` cold start+QML+shutdown.

## Phases 18, 19 & 20 — Release Build, Packaging & Clean-Env Validation (2026-12-18)
- `scripts\package_portable.ps1` -> Release build (`0` errors), Release `ctest` (`8/8` passed in `8.56s`), `windeployqt`, and `dist\Devi-v0.1.0-windows-x64.zip` (`35.7 MB`).
- `scripts\build_installer.ps1` -> `dist\Devi-Setup-v0.1.0-x64.exe` (`24.89 MB`, Inno Setup `6.7.3`, unsigned).
- `scripts\run_system_verify.ps1 -SanitizedPath` on `dist\Devi-v0.1.0-windows-x64\Devi.exe` -> **PASS** (`0` warnings in `devi.log`, `58.74 MB` private RAM, `0%` idle CPU).
