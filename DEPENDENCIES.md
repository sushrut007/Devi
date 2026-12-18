# Dependencies & Third-Party Attribution

| Component | Version / Source | Purpose | License |
|---|---|---|---|
| **Qt 6** | 6.8.3 (`msvc2022_64`, dynamically linked) | UI (`Quick`, `QuickControls2`, `Widgets` tray), `Network`, `Sql`, `Svg`, `Test` | LGPL-3.0 / GPL-3.0 |
| **Vanni (`Vaani`)** | `v0.2.0` (`sushrut007/Vanni`) | Extracted speech/audio/VAD/post-processing/injection engine (`devi_speech`) | MIT |
| **whisper.cpp** | `1.7.6` (via Vanni) | Local offline Whisper inference & built-in Silero VAD execution | MIT |
| **ggml** | Bundled with `whisper.cpp` (via Vanni) | Tensor runtime (`ggml.dll`, `ggml-base.dll`, `ggml-cpu.dll`) | MIT |
| **Silero VAD** | `ggml-silero-v6.2.0.bin` (runtime download) | Voice activity detection model | MIT |
| **PortAudio** | Windows x64 WASAPI (`portaudio_x64.dll`) | Low-latency microphone audio capture | MIT |
| **Windows SDK** | `10.0.26100.0` | `UIAutomation`, `GDI+`, `WinCred`, `SAPI 5.4`, `Shell32`, `User32` | Windows SDK |
| **Inno Setup** | `6.7.3` (build-time packaging only) | Windows Installer (`Devi-Setup-v*-x64.exe`) | Inno Setup License |
