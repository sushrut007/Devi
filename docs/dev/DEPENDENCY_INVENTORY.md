# Devi Dependency & Toolchain Inventory

Last verified: 2026-12-18 (Phase 1 Environment Audit)

## 1. Host Environment
| Component | Detected Value | Status |
|---|---|---|
| OS | Microsoft Windows 11 Home Single Language (10.0.22631, 64-bit) | Verified |
| Architecture | x64 (`x86_64`) | Verified |
| Windows SDK | `10.0.26100.0` (`C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0`) | Verified |
| SAPI Desktop Recognizer | `MS-1033-80-DESK` (`en-US`) installed natively | Verified |

## 2. Compilers, Build & Developer Tools
| Tool | Detected Path / Version | Status |
|---|---|---|
| Visual Studio | Visual Studio Community 2026 `18.11.4` (`C:\Program Files\Microsoft Visual Studio\18\Community`) | Verified |
| MSVC Toolset | `v145` (`14.51`), `vcvars64.bat` present | Verified |
| CMake | `4.3.2` (`C:\Program Files\CMake\bin\cmake.exe`) | Verified |
| Ninja | `C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe` | Verified |
| Git | `D:\Work Space\Git\cmd\git.exe` | Verified |
| Python | `3.14.5` (`C:\Program Files\PyManager\python.exe`) | Verified |
| `winget` | `C:\Users\sushr\AppData\Local\Microsoft\WindowsApps\winget.exe` | Verified |
| `vcpkg` | Not installed (not required; Qt 6 + Windows SDK + Vanni deps cover stack) | Evaluated |
| Inno Setup (`iscc.exe`) | `C:\Users\sushr\AppData\Local\Programs\Inno Setup 6\ISCC.exe` (`6.7.3`) | Verified (Phase 4 user-scope install) |

## 3. Qt 6 Installation & Modules
- **Prefix Path:** `D:\Qt\6.8.3\msvc2022_64`
- **Tools Verified:** `windeployqt.exe`, `qmllint.exe`, `qmltestrunner.exe`, `moc.exe`, `rcc.exe`
- **Installed CMake Packages Verified:**
  - `Qt6Core`, `Qt6Gui`, `Qt6Widgets`, `Qt6Network`, `Qt6Concurrent`, `Qt6Sql`, `Qt6Svg`
  - `Qt6Quick`, `Qt6QuickControls2`, `Qt6QuickLayouts`, `Qt6QuickDialogs2`, `Qt6QuickEffectsPrivate`, `Qt6QuickVectorImage`
  - `Qt6Test`, `Qt6QuickTest`

## 4. Speech & Audio Dependencies (Reused from Vanni `D:\Work Space\Repo\Vanni`)
| Library | Header / Import Lib | Runtime DLL(s) | License | Source |
|---|---|---|---|---|
| `whisper.cpp` (1.7.6) | `whisper.h`, `whisper.lib` | `whisper.dll` | MIT | `D:\Work Space\Repo\Vanni\src\third_party\include\` |
| `ggml` | `ggml.h`, `ggml-alloc.h`, `ggml-backend.h`, `ggml-cpu.h`, `ggml.lib` | `ggml.dll`, `ggml-base.dll`, `ggml-cpu.dll` | MIT | `D:\Work Space\Repo\Vanni\src\third_party\include\` |
| `PortAudio` (WASAPI) | `portaudio.h`, `pa_win_wasapi.h`, `pa_win_waveformat.h`, `portaudio_x64.lib` | `portaudio_x64.dll` | MIT | `D:\Work Space\Repo\Vanni\src\third_party\include\` |
| Silero VAD (via whisper.cpp) | Built into `whisper.h` (`whisper_vad_params`) | Runtime model `ggml-silero-v6.2.0.bin` (~900 KB) | MIT | Downloaded at first-run or imported from Vanni |

## 5. Native Windows System APIs (Zero Extra Dependencies)
- `UIAutomationClient.h` / `UIAutomation.h` (`IUIAutomation` COM) — screen accessibility inspection
- `dxgi1_2.h` / `d3d11.h` / `wingdi.h` — multi-monitor DPI-aware screen capture
- `wincred.h` (`CredWriteW`, `CredReadW`, `CredDeleteW`) — encrypted OS credential storage
- `sapi.h` (`ISpRecognizer`, `ISpRecoContext`, `ISpRecoGrammar`) — local offline wake word engine
- `user32.lib`, `shell32.lib`, `psapi.lib`, `ole32.lib`, `oleaut32.lib`, `advapi32.lib`
