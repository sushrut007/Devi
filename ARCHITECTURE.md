# Devi Architecture

## Module Dependency Hierarchy

```text
                +------------------+
                |     Devi.exe     |  (main.cpp, TrayController, SingleInstanceGuard, GlobalHotkeyManager)
                +--------+---------+
                         |
        +----------------+----------------+------------------+
        |                                 |                  |
+-------v--------+               +--------v-------+   +------v-------+
|    devi_ui     |               |   devi_agent   |   |  devi_voice  |
| (QML, ThemeMgr |               | (Orchestrator, |   | (DeviSpeech, |
|  AppViewModel, |               |  IntentRouter, |   |  SapiWakeWord|
|  FloatHelper)  |               |  ToolRegistry) |   |  WakeManager)|
+-------+--------+               +---+----+---+---+   +------+-------+
        |                            |    |   |              |
        |            +---------------+    |   +-------+      |
        |            |                    |           |      |
        |     +------v-----+      +-------v----+   +--v------v----+
        |     |  devi_ai   |      |devi_screen |   | devi_speech  | (Extracted Vanni, C++17)
        |     | (Gemini,   |      |(UIA, GDI+, |   | (Whisper,    |
        |     |  OpenAI,   |      | Privacy)   |   |  Silero VAD, |
        |     |  OpenRtr,  |      +-----+------+   |  PortAudio)  |
        |     |  Local)    |            |          +------+-------+
        |     +------+-----+      +-----v------+          |
        |            |            |devi_auto   |          |
        |            |            |(Schema,    |          |
        |            |            | Risk, Win32|          |
        |            |            | SendInput) |          |
        |            |            +-----+------+          |
        +------------+------------------+-----------------+
                                        |
                                 +------v------+
                                 |  devi_core  |
                                 | (AppPaths,  |
                                 |  DeviLogger,|
                                 |  Settings,  |
                                 |  WinCred,   |
                                 |  HistoryDB) |
                                 +-------------+
```

## Threading & Concurrency Model

1. **GUI Thread (`QApplication`):** QML scene graph, `QSystemTrayIcon`, `GlobalHotkeyManager`, `AppViewModel`, `AgentOrchestrator` state coordination. Never performs synchronous I/O, inference, or UIA walks.
2. **Audio Capture Thread (`AudioProcessor`):** PortAudio WASAPI real-time callback delivers `QVector<qint16>` safely by value via `Qt::QueuedConnection` and feeds `WakeWordManager` when passive wake listening is active.
3. **Speech Worker (`WhisperWorker`):** Serialized background inference using `whisper.cpp` 1.7.6 and built-in Silero VAD (`ggml-silero-v6.2.0.bin`).
4. **Wake Word Worker (`SapiWakeWordEngine`):** Dedicated thread running COM `CLSID_SpInprocRecognizer` over a custom `PcmRingSpStream` (`ISpStreamFormat`) fed by `AudioProcessor`.
5. **Network / AI (`QNetworkAccessManager`):** Single shared connection pool with non-blocking `readyRead` SSE parsing, `QTimer` timeouts, and `QNetworkReply::abort()` cancellation.
6. **Screen & Automation Workers (`QtConcurrent::run`):** Dedicated COM STA contexts for `IUIAutomation` queries and `Win32AutomationEngine` execution, polling `std::atomic<bool> m_emergencyStop` continuously.

## Key Architectural Decisions
- **QML + `QApplication` (`QSystemTrayIcon`):** Combines hardware-accelerated QML animations and frameless `WS_EX_NOACTIVATE` floating UI with rock-solid Win32 system tray support.
- **No Child-Process Hacks:** Unlike Electron apps that spawn PowerShell/HTTP wrappers, Devi runs Whisper, Silero VAD, SAPI wake word, UI Automation, screen capture, and `SendInput` natively in-process.
- **Mode A vs Mode B Isolation:** Dictation (`CtrlMode::AlwaysDictation` -> `ExternalTextInjector`) never enters the AI agent; AI Commands (`CtrlMode::AlwaysCommand` -> `AgentOrchestrator`) never paste raw text into external apps.
