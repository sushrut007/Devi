# Security & Privacy Policy

## Local vs. Network Boundaries
- **Speech Transcription & Wake Word:** Run **100% locally** on your Windows PC via Vanni (`whisper.cpp` + Silero VAD) and Windows SAPI 5.4. Raw microphone audio is never uploaded by Devi.
- **AI Reasoning:** Runs on your configured provider (Google Gemini, OpenRouter, OpenAI-compatible, or local Ollama). When using local Ollama, prompts never leave your machine. When using a cloud provider, only the text command and authorized context are transmitted over HTTPS.
- **Screen Understanding:**
  - Local Windows UI Automation (`IUIAutomation`) explicitly skips controls marked `UIA_IsPasswordPropertyId == true`.
  - `PrivacyGuard` blocks inspection and capture whenever a matching sensitive process or title (e.g., `1password.exe`, `bitwarden.exe`, `keepassxc.exe`, `InPrivate`, `Incognito`, or user-defined rules) is in the foreground.
  - **Cloud Vision Screenshots** are disabled by default and never attached to cloud AI requests unless explicitly enabled under **Privacy & Permissions**.

## Credential Storage
- API keys are stored encrypted by Windows via **Windows Credential Manager (`CredWriteW` / `CredReadW` / `CredDeleteW`)** under the `Devi/provider_<id>` target namespace.
- API keys are never stored in `settings.ini`, SQLite history, or source files.
- `DeviLogger` applies regex redaction (`Bearer`, `x-goog-api-key`, `sk-*`, `AIza*`) before writing log files.

## Automation Safeguards
- AI tools are constrained to a validated `AutomationAction` JSON schema; arbitrary raw shell execution is disallowed without explicit user approval.
- `RiskClassifier` enforces **mandatory user approval** (`AutomationApprovalDialog`) for high-risk actions (deleting files, sending messages, purchases, security/registry tools, `Alt+F4`, shells).
- Global **Emergency Stop (`Ctrl+Alt+X` / `Stop` button)** halts execution atomically.
