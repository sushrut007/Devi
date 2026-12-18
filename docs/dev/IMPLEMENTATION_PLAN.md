# Devi Master Implementation Plan

## Architecture Layers & Dependency DAG (Zero Circular Dependencies)
1. **`devi_logging` + `devi_core_types`**: `DeviLogger` (rotating logs + regex secret scrubber), `Devi::Result<T>`, `AppPaths`.
2. **`devi_config_storage`**: `SettingsStore`, `CredentialStore` (WinCred), `HistoryStore` (SQLite), `PrivacyPolicy`.
3. **`devi_speech`** (`third_party/vanni_speech`): Extracted Vanni `AudioProcessor`, `SpeechRecognitionManager`, `WhisperRecognizer`, `SileroVad`, `LanguageProcessing`, `VaaniModelCatalog`, `VaaniModelDownloader`, `ExternalTextInjector`, `GlobalPushToTalkMonitor`.
4. **`devi_wakeword`**: `IWakeWordEngine`, `SapiWakeWordEngine`, `VadWhisperWakeWordEngine`, `AudioRingBuffer`.
5. **`devi_ai`**: `IAIProvider`, `AIProviderRegistry`, `OpenAICompatibleProvider` (OpenAI + OpenRouter + custom), `GeminiProvider`, `LocalLLMProvider` (Ollama).
6. **`devi_screen`**: `Win32UIAInspector` (COM STA), `Win32ScreenCapture` (DXGI/GDI+), `PrivacyGuard`, `ScreenContextService`.
7. **`devi_automation`**: `AutomationAction` schema/validator, `RiskClassifier`, `Win32AutomationEngine`, `EmergencyStopController`.
8. **`devi_agent`**: `ToolRegistry`, `IntentRouter`, `AgentOrchestrator`, `ExecutionMonitor`.
9. **`devi_ui` + `Devi` executable**: `AppController`, `DeviSpeechService`, `AudioSessionCoordinator`, `ThemeManager`, ViewModels, QML views (15 screens), `FloatingAssistantWindow`, `TrayController`, `SingleInstanceGuard`.

## Phase Map (1–20)
- **Phases 1–3:** Environment audit, Vanni speech integration analysis, ADRs & architecture plan *(Completed)*
- **Phase 4:** Env verification scripts, CMakePresets, Inno Setup availability check
- **Phase 5:** CMake foundation, logging, config, WinCred, SQLite history, tray, single-instance
- **Phase 6:** Design tokens, ThemeManager, ViewModels, QML shell & 15 screens + screenshot audit
- **Phase 7:** Vanni `devi_speech` extraction & Mode A/B wiring + model management
- **Phase 8:** Wake word engine & unified audio stream sharing + CPU/RAM benchmark
- **Phase 9:** AI providers (OpenRouter, OpenAI-compat, Gemini, Local LLM) + streaming + mock HTTP tests
- **Phase 10:** Screen capture & UIA inspection + privacy gates
- **Phase 11:** Windows desktop automation engine + risk classifier + emergency stop
- **Phase 12:** AI Agent reasoning & execution loop + approval gate
- **Phase 13:** Floating Assistant (`WS_EX_NOACTIVATE`, drag, waveform, live streaming, focus tests)
- **Phase 14:** Full settings, auto-start, permissions & persistence audit across all 15 screens
- **Phase 15:** Consolidated `CTest` unit/integration/UI/automation test suite
- **Phase 16:** End-to-end live system testing
- **Phase 17:** Real profiling & resource optimization
- **Phase 18:** Release build, `windeployqt` portable zip & Windows Setup installer
- **Phase 19:** Clean-environment validation (sanitized `PATH` & isolated `LOCALAPPDATA`)
- **Phase 20:** Documentation suite (`README`, `BUILDING`, `ARCHITECTURE`, `CONTRIBUTING`, `SECURITY`, `DEPENDENCIES`, `TESTING`, `docs/user/*`) & Final Completion Audit
