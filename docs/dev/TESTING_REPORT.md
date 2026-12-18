# Devi Testing Report

All unit, integration, UI, automation, and system test runs are recorded here with exact commands, counts, and limitations.

---
*(Ready for Phase 5+ test execution)*

## Phase 5 — Unit & Smoke Tests (2026-12-18)
- Suite: `unit_foundation` (`ctest --preset windows-msvc-debug --output-on-failure`)
- Result: **1/1 passed** (`testLoggerRedaction`, `testSettingsPersistence`, `testHistoryStoreCrud`, `testCredentialStoreRoundTrip`, `testAppPathsOverride`) in `0.08s`–`0.34s`.
- Live launch smoke (`Devi.exe --smoke-exit`): **Passed** (exit code `0`).

## Phase 6 — UI Rendering & Screenshot Tests (2026-12-18)
- Suite: `ui_rendering` (`test_ui.cpp`)
- Result: **2/2 suites passed** (`unit_foundation` 0.08s, `ui_rendering` 3.78s).
- Verified: All 11 pages + Setup Wizard + Floating Assistant + Active Voice Overlay + Approval Dialog + dynamic resize + Light/Dark palette switch + pixel-diff screenshot verification.

## Phases 7 & 8 — Speech & Wake Word Integration Tests (2026-12-18)
- `integration_vanni_speech`: **Passed** (`0.11s`) — verified model catalog, Silero VAD constants, `RecognitionSessions` owner isolation, `OptimizedPostProcessor`, and graceful missing-model startup.
- `integration_wakeword`: **Passed** (`3.34s`) — verified `CLSID_SpInprocRecognizer` + `PcmRingSpStream` detects synthesized 16 kHz `"Hey Davy"` -> `"Hey Devi"` at `0.98` confidence.
- **Total CTest:** **4/4 suites passed**.

## Phases 9 & 10 — AI & Screen Integration Tests (2026-12-18)
- `integration_ai_providers`: **Passed** (`0.41s`) — verified mock HTTP/SSE streaming, incremental tool call parsing, Bearer/Gemini header auth, and usage extraction.
- `integration_screen_context`: **Passed** (`0.37s`) — verified `PrivacyGuard` app/title blocklist, cloud-vision authorization gate, Win32 capture, and async UIA context snapshot.
- **Total CTest:** **6/6 suites passed**.

## Phases 11 & 12 — Automation Safety & Agent Integration Tests (2026-12-18)
- `automation_safety`: **Passed** (`1.41s`) — verified schema rejection, `Low`/`Medium`/`High` risk policies, `<500ms` Emergency Stop abort, and async UIA click against a controlled Qt test harness widget.
- `integration_agent_pipeline`: **Passed** (`0.26s`) — verified deterministic fast-path routing, high-risk `Alt+F4` approval block/denial, and SQLite audit logging.
- **Total CTest:** **8/8 suites passed**.

## Phases 13 & 14 — Floating Assistant & UI Verification (2026-12-18)
- `ui_rendering`: **Passed** (`4.63s`) — verified off-screen multi-monitor floating bar coordinate clamping and overlay states.
- **Total CTest:** **8/8 suites passed**.

## Phases 15, 16 & 17 — System Lifecycle & Performance Tests (2026-12-18)
- **All 8 CTest Suites (`Debug`):** **8/8 passed** (`9.69s`).
- **System Verification (`Devi.exe`):**
  - Cold start + QML load + `--smoke-exit`: `2050 ms` (includes `450 ms` smoke timer -> ~`1.6s` actual).
  - Idle Working Set: `145.46 MB` | Idle Private Bytes: `62.5 MB` | Idle CPU: `0%`.
  - Single-instance second launch: exited `0` and signalled primary instance cleanly.
  - Zero runtime warnings in `devi.log`.

## Phases 18 & 19 — Release & Clean-Environment Validation (2026-12-18)
- **All 8 CTest Suites (`Release`):** **8/8 passed** (`8.56s`).
- **Sanitized-PATH Clean-Environment Portable Run:**
  - Executable: `dist\Devi-v0.1.0-windows-x64\Devi.exe` (`PATH` restricted to `System32` + `Windows`).
  - Smoke Start+Exit: `2045 ms` | Idle Working Set: `111.04 MB` | Idle Private Memory: `58.74 MB` | Idle CPU: `0%` | Second Instance RC: `0` | Log warnings: `0`.
- **Verification Scope Limitations:** Live cloud AI API calls (Gemini/OpenRouter/OpenAI) and live spoken microphone dictation with a downloaded Whisper `.bin` model were not executed interactively due to absence of user API keys and pre-downloaded `.bin` models on disk; those paths are verified via local `QTcpServer` SSE mocks, synthesized 16 kHz SAPI audio, and Vanni module tests.
