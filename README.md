# Devi — Native AI Desktop Assistant

Devi is a native Windows 10/11 (64-bit) desktop voice and screen AI assistant built in **Modern C++ (C++20)** and **Qt 6 (Qt Quick / QML + Widgets Tray)** with **CMake**.

Devi provides hands-free natural-language control, screen awareness, desktop automation, and offline voice dictation—using your existing **[Vanni](https://github.com/sushrut007/Vanni)** speech-to-text engine (`whisper.cpp` + Silero VAD + PortAudio WASAPI) as its local transcription layer.

---

## Relationship Between Devi and Vanni

- **Vanni** (`D:\Work Space\Repo\Vanni`, internal project `Vaani`) is Devi's offline speech-to-text backbone.
- Rather than duplicating Whisper/PortAudio or spawning an external `Vaani.exe` process, Devi extracts Vanni's non-widget C++ modules (`AudioProcessing`, `SpeechRecognition`, `LanguageProcessing`, `Models`, `Injection`, `Input`) into a dedicated Qt-Widgets-free static library (`devi_speech` under `third_party/vanni_speech/`).
- If you already have speech models downloaded by Vanni under `%LOCALAPPDATA%\Vaani\models\`, Devi automatically detects them and lets you import/reuse them in one click.

---

## Core Capabilities

- **Explicit Dual Voice Modes:**
  - **Mode A — Dictation (`F8` / toggle):** Transcribes locally via Vanni and injects text into your focused external window (with clipboard backup/restore and Unicode keystroke fallback).
  - **Mode B — AI Command (`F9` / Floating Bar / Wake Word):** Sends your transcribed command to Devi's AI agent pipeline (`IntentRouter` -> `ScreenContextService` -> `AIProviderRegistry` -> `Win32AutomationEngine`).
- **Local Wake Word:** Offline `"Hey Devi"`, `"Hello Devi"`, `"Okay Devi"` detection via in-process Windows SAPI 5.4 (`CLSID_SpInprocRecognizer`) sharing `AudioProcessor`'s single WASAPI stream.
- **Modular AI Providers:** Google Gemini (native REST/SSE + vision + function calling), OpenRouter, OpenAI-compatible endpoints, and Local LLMs (Ollama).
- **Screen Understanding & Privacy Gates:** Local Windows UI Automation (`IUIAutomation`) + DPI-aware multi-monitor capture, password-field exclusion (`IsPassword`), sensitive-app blocklist, quick **Pause Screen Access**, and explicit Cloud Vision authorization.
- **Safe Desktop Automation:** Validated action schema, tiered risk classification (`LOW` / `MEDIUM` / `HIGH`), mandatory approval dialog for consequential actions, and global **Emergency Stop (`Ctrl+Alt+X`)**.
- **Floating Assistant (`Ctrl+Alt+Space`):** Non-focus-stealing (`WS_EX_NOACTIVATE`), draggable, multi-monitor clamped toolbar with live audio waveform and expandable reply drawer.
- **Multilingual Support:** English, Hindi, and Hinglish.

---

## Quick Start

1. Download or build the Windows x64 package (`Devi-Setup-v0.1.0-x64.exe` or `Devi-v0.1.0-windows-x64.zip`).
2. Launch `Devi.exe` (note: Windows binaries are currently **unsigned**; verify source/checksum before running).
3. Complete the **First-Run Setup Wizard**:
   - Select/verify your microphone.
   - Download a Vanni Whisper + Silero VAD model (`base-q8`, ~150 MB) or click **Import Models from Vanni**.
   - Optionally connect Google Gemini, OpenRouter, OpenAI, or Local Ollama (or skip for offline dictation-only use).

For detailed guides, see:
- [User Setup, AI Providers, Voice Models & Troubleshooting](docs/user/USER_GUIDE.md)
- [Building from Source](BUILDING.md)
- [Architecture Overview](ARCHITECTURE.md)
- [Security & Privacy](SECURITY.md)
- [Dependencies & Licenses](DEPENDENCIES.md)
- [Testing & Verification](TESTING.md)

---

## License

Licensed under the [MIT License](LICENSE). Third-party notices are documented in [DEPENDENCIES.md](DEPENDENCIES.md).
