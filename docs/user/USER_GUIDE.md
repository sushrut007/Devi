# Devi User Guide

## 1. Installation
- **Installer (`Devi-Setup-v0.1.0-x64.exe`):** Installs per-user under `%LOCALAPPDATA%\Programs\Devi` without requiring Administrator privileges, with optional Start Menu, Desktop, and Windows Startup shortcuts.
- **Portable (`Devi-v0.1.0-windows-x64.zip`):** Extract anywhere and run `Devi.exe`.

## 2. First-Run Setup
1. **Microphone Check:** Verify your microphone in Step 2. If Windows blocks mic access, click **Open Windows Microphone Privacy** to enable desktop app microphone access.
2. **Speech Models (Vanni):**
   - If you already use **Vanni**, click **Import Models from Vanni** to reuse your downloaded Whisper + Silero VAD files instantly.
   - Otherwise, click **Download Recommended (base-q8)** (~150 MB + 900 KB Silero VAD).
3. **AI Provider:** Connect **Google Gemini**, **OpenRouter**, **OpenAI**, or **Local Ollama** (or skip if you only want offline voice dictation).

## 3. Using Voice Modes
- **Mode A — Dictation (`F8`):** Hold `F8` (or double-tap for hands-free) to dictate text into Notepad, browsers, VS Code, or any focused text field.
- **Mode B — AI Command (`F9` / Floating Bar / Wake Word):**
  - Press `Ctrl+Alt+Space` to toggle the Floating Assistant.
  - Enable **"Hey Devi"** in **Voice & Wake** to speak hands-free.
  - Say commands in English, Hindi, or Hinglish (e.g., *"Open Notepad and type meeting notes"*, *"Notepad kholo"*, *"Summarize what is on my screen"*).
- **Emergency Stop:** Press `Ctrl+Alt+X`, `Esc` in the Floating Bar, or click **Stop**.

## 4. Troubleshooting
- **Missing Speech Model:** Open **Speech Models** and download `base-q8` or import from Vanni.
- **Hotkey Conflict Warning:** Another app (or IME) already owns that shortcut; change the hotkey in **Voice & Wake** or **Automation**.
- **Automation Blocked on Admin App:** Windows UIPI blocks non-elevated apps from clicking/typing into Administrator windows.
- **Logs:** Open **Preferences → Open Logs Folder** (`%LOCALAPPDATA%\Devi\logs\devi.log`).
