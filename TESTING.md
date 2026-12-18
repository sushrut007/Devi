# Testing & Quality Assurance

## Automated Test Suites (`CTest`)

Run all automated suites from PowerShell:
```powershell
.\scripts\run_build.ps1 -Config Debug -Test
# or Release:
.\scripts\run_build.ps1 -Config Release -Test
```

| Test Target | Category | Coverage |
|---|---|---|
| `unit_foundation` | Unit | Secret redaction in logs, `SettingsStore` INI persistence, SQLite `HistoryStore` CRUD, `CredentialStore` WinCred round-trip, `AppPaths` |
| `ui_rendering` | UI | All 11 main pages, Setup Wizard, Floating Bar clamping, Approval Dialog, dynamic resize, Light/Dark theme screenshot pixel verification |
| `integration_vanni_speech` | Integration | Vanni model catalog, Silero VAD constants, `RecognitionSessions` owner isolation, `OptimizedPostProcessor`, missing-model startup |
| `integration_wakeword` | Integration | Windows SAPI `CLSID_SpInprocRecognizer` + `PcmRingSpStream` detecting synthesized 16 kHz `"Hey Davy"` -> `"Hey Devi"` |
| `integration_ai_providers` | Integration | Mock HTTP/SSE server verifying OpenRouter/OpenAI SSE deltas, incremental tool call parsing, Gemini REST/SSE, auth headers, usage |
| `integration_screen_context` | Integration | `PrivacyGuard` app/title blocklist, Cloud Vision gate, DPI-aware screen capture + JPEG encoding, async UIA context |
| `automation_safety` | Automation | Schema validation, `Low`/`Medium`/`High` risk policies, `<500ms` Emergency Stop abort, async UIA click on controlled test widget |
| `integration_agent_pipeline` | Integration | Deterministic `IntentRouter` fast-path + multi-step `AgentOrchestrator` high-risk approval denial & SQLite audit |

## System & Clean-Environment Verification
```powershell
.\scripts\run_system_verify.ps1 -ExePath ".\dist\Devi-v0.1.0-windows-x64\Devi.exe" -SanitizedPath
```
Verifies cold startup, idle RAM/CPU, `SingleInstanceGuard` second-instance activation, clean exit, and zero missing DLLs under a sanitized `PATH`.

See [docs/dev/TESTING_REPORT.md](docs/dev/TESTING_REPORT.md) for recorded test execution logs and known hardware/credential verification scopes.
