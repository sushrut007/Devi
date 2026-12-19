<div align="center">

<img src="resources/icons/devi.svg" width="96" height="96" alt="Devi — Open-Source Native Windows AI Desktop Assistant Logo" />

# Devi — Open-Source Native AI Desktop Assistant for Windows

**A fast, privacy-first, open-source Windows 10/11 desktop AI assistant & computer-use agent — built natively in C++20 & Qt 6.**

*Hands-free voice dictation, local `"Hey Devi"` wake word, screen understanding, and safe desktop automation with Google Gemini, OpenRouter, OpenAI, or 100% offline Local LLMs (Ollama) — **a free, open-source, privacy-respecting alternative to ChatGPT Skydive**.*

[![Release v0.1.0](https://img.shields.io/github/v/release/sushrut007/Devi?style=for-the-badge&color=2563eb)](https://github.com/sushrut007/Devi/releases/latest)
[![Platform](https://img.shields.io/badge/Platform-Windows%2010%2F11%20x64-0078D6?style=for-the-badge&logo=windows)](https://github.com/sushrut007/Devi/releases/latest)
[![Stack](https://img.shields.io/badge/Built%20With-C%2B%2B20%20%7C%20Qt%206-41CD52?style=for-the-badge&logo=qt)](ARCHITECTURE.md)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg?style=for-the-badge)](LICENSE)

[**Download Windows Installer (`Devi-Setup-v0.1.0-x64.exe`)**](https://github.com/sushrut007/Devi/releases/latest/download/Devi-Setup-v0.1.0-x64.exe) · [**Download Portable ZIP**](https://github.com/sushrut007/Devi/releases/latest/download/Devi-v0.1.0-windows-x64.zip) · [**User Guide**](docs/user/USER_GUIDE.md)

</div>

---

## Why Devi? (Devi vs. ChatGPT Skydive)

Proprietary desktop agents like **ChatGPT Skydive** lock computer-use features behind expensive **ChatGPT Pro / Business Premium** subscriptions, restrict regional access, stream continuous desktop video & raw microphone audio to cloud servers, and tie you exclusively to one vendor's models.

**Devi gives you native Windows speed, full source transparency, model freedom, and local-first privacy—completely free under the MIT License.**

| Feature / Capability | **Devi (Open-Source, Native C++ / Qt 6)** | **ChatGPT Skydive (Proprietary Cloud)** |
|---|---|---|
| **Cost & Subscription** | **100% Free & Open Source (MIT)** — Bring Your Own Key (BYOK) or run **free offline Local LLMs (Ollama)** | Requires high-tier **ChatGPT Pro** or **Business Premium** subscription |
| **AI Model Freedom** | **Google Gemini**, **OpenRouter** (Claude, GPT, DeepSeek, Llama, etc.), **OpenAI-compatible**, or **Local Ollama** | Locked exclusively to OpenAI models |
| **Voice & Wake Word Privacy** | **100% Local & Offline** via [Vanni](https://github.com/sushrut007/Vanni) (`whisper.cpp` + Silero VAD) & Windows SAPI `"Hey Devi"` — raw mic audio never leaves your PC | Streams raw audio tokens to cloud servers |
| **Screen Understanding** | **Local Windows UI Automation (`IUIAutomation`) first** — structured control tree without streaming video; **Cloud Vision screenshots are opt-in & off by default** | Streams live desktop video feed to the cloud |
| **Sensitive App & Password Protection** | Built-in **PrivacyGuard** skips `IsPassword` fields and blocks password managers (`1Password`, `Bitwarden`, `KeePassXC`, `InPrivate`/`Incognito`) automatically | Relies on user manually closing sensitive windows |
| **Dedicated Offline Dictation** | Separate **Mode A (Dictation, `F8`)** vs. **Mode B (AI Command, `F9`)** — offline speech-to-text into any app without AI token cost | Mixed into cloud session quota |
| **Safety & Action Approval** | **Validated action schema**, tiered risk classifier (`LOW` / `MEDIUM` / `HIGH`), mandatory approval prompt for risky actions, + global **Emergency Stop (`Ctrl+Alt+X`)** | Automated cloud guardrails without local open-source auditability |
| **Deterministic Fast-Path** | Common commands (*"Open Notepad"*, *"Show desktop"*, *"Notepad kholo"*) execute **instantly locally with zero LLM latency or API cost** | Every prompt routes through cloud inference |
| **Regional Availability** | **Works worldwide** (including EEA, UK, Switzerland, India, US) | Restricted in EEA, UK, and Switzerland at rollout |
| **Resource Footprint** | Native C++20 / Qt 6 (~**59 MB** private RAM idle, **0%** idle CPU) | Heavy web/Electron-style desktop host + cloud streaming overhead |

---

## How Devi Outperforms Cloud-Only Computer-Use Tools

1. **Zero-Cost Local Speech + Deterministic Fast-Path:** Ordinary voice dictation (`F8`) and quick desktop commands (*"Open Calculator"*, *"Notepad kholo"*, *"Pause screen access"*) never touch the internet or spend AI tokens.
2. **True Offline Mode (Vanni + Ollama):** Pair Devi's offline **Vanni** (`whisper.cpp` + Silero VAD) speech recognition with a local **Ollama** model to get a 100% air-gapped desktop AI assistant on Windows.
3. **Privacy by Architecture, Not Policy:** Even when using cloud reasoning (Gemini / OpenRouter / OpenAI), Devi inspects your active window via local Win32 UI Automation (`IUIAutomation`) and omits password fields and blocked apps before forming any prompt. Screenshots are never uploaded unless you explicitly enable Cloud Vision.
4. **Multilingual Voice Built In (English, Hindi & Hinglish):** Speak naturally in English, Hindi, or code-mixed Hinglish (*"Notepad kholo aur meeting notes likho"*) with local Whisper transcription.
5. **Non-Focus-Stealing Floating Assistant (`Ctrl+Alt+Space`):** Built natively with Win32 `WS_EX_NOACTIVATE` so invoking Devi never steals focus from the document, IDE, or browser you are working in.

---

## Core Capabilities

- **Dual Isolated Voice Modes:**
  - **Mode A — Offline Dictation (`F8` / double-tap hands-free):** Transcribes locally via Vanni and injects text directly into your focused Windows application (clipboard backup/restore + Unicode `SendInput` fallback).
  - **Mode B — AI Command (`F9` / Floating Bar / Wake Word):** Routes voice or text commands through `IntentRouter` → `ScreenContextService` → `AIProviderRegistry` → `Win32AutomationEngine`.
- **Offline Wake Word (`"Hey Devi"`, `"Hello Devi"`, `"Okay Devi"`):** Runs in-process via Windows SAPI 5.4 (`CLSID_SpInprocRecognizer`) sharing `AudioProcessor`'s single WASAPI microphone stream with zero audio conflicts.
- **Modular AI Providers:**
  - **Google Gemini** (native REST/SSE streaming, multimodal vision, function calling)
  - **OpenRouter** (access Claude, GPT, Gemini, DeepSeek, Llama via one key)
  - **OpenAI-Compatible** (OpenAI, Groq, Together, LM Studio, vLLM, custom servers)
  - **Local LLMs (Ollama)** (zero cloud dependency)
- **OS-Encrypted API Keys:** Credentials are stored exclusively in **Windows Credential Manager** (`CredWriteW`) and redacted from all application logs.
- **Complete 15-Screen Native UI:** Dashboard, AI Connections, Provider Config, Voice & Wake Settings, Speech Model Manager, Automation Settings, Privacy & Permissions, Languages, SQLite Activity History, Preferences (Auto/Light/Dark themes), About, First-Run Setup Wizard, Active Voice Overlay, Floating Bar, and High-Risk Approval Dialog.

---

## Relationship Between Devi and Vanni

- **[Vanni](https://github.com/sushrut007/Vanni)** is Devi's offline speech-to-text engine (`whisper.cpp` 1.7.6 + Silero VAD `ggml-silero-v6.2.0.bin` + PortAudio WASAPI).
- Rather than spawning a separate `Vaani.exe` process or duplicating Whisper infrastructure, Devi integrates Vanni's non-widget C++ speech, audio, VAD, language post-processing, and text-injection modules directly in-process via the `devi_speech` static library (`third_party/vanni_speech/`).
- If you already use Vanni and have models under `%LOCALAPPDATA%\Vaani\models\`, Devi detects them automatically and lets you import them with one click.

---

## Quick Start (Windows 10 / 11 64-bit)

1. **Download:** Grab [`Devi-Setup-v0.1.0-x64.exe`](https://github.com/sushrut007/Devi/releases/latest/download/Devi-Setup-v0.1.0-x64.exe) (per-user installer, no admin required) or [`Devi-v0.1.0-windows-x64.zip`](https://github.com/sushrut007/Devi/releases/latest/download/Devi-v0.1.0-windows-x64.zip) (portable).
   > **Note:** Release binaries are currently **unsigned**; verify source or build directly from source if preferred.
2. **First-Run Wizard:**
   - Verify your microphone & Windows microphone permissions.
   - Download `base-q8` (~80 MB + 900 KB Silero VAD) or click **Import Models from Vanni**.
   - Connect Google Gemini, OpenRouter, OpenAI, or Local Ollama (or skip for offline dictation-only mode).
3. **Start Using Devi:**
   - Hold **`F8`** to dictate text into any app.
   - Press **`Ctrl+Alt+Space`** for the Floating Bar or **`F9`** for AI commands.
   - Press **`Ctrl+Alt+X`** anytime for instant Emergency Stop.

---

## Documentation

| Document | Description |
|---|---|
| [User Guide](docs/user/USER_GUIDE.md) | Installation, first-run setup, AI providers, voice models & troubleshooting |
| [Architecture](ARCHITECTURE.md) | C++20 / Qt 6 module DAG, threading model, Vanni & Win32 UIA internals |
| [Building from Source](BUILDING.md) | Toolchain setup, CMake presets, portable ZIP & Inno Setup packaging |
| [Security & Privacy](SECURITY.md) | Credential Manager encryption, PrivacyGuard rules, risk classification |
| [Testing](TESTING.md) | Automated `CTest` suites (unit, UI, speech, wake word, AI, screen, automation, agent) |
| [Dependencies](DEPENDENCIES.md) | Third-party libraries, versions, and MIT/LGPL attribution |
| [Contributing](CONTRIBUTING.md) | Code standards and PR guidelines |

---

## License

Released under the [MIT License](LICENSE). See [DEPENDENCIES.md](DEPENDENCIES.md) for third-party licenses.
