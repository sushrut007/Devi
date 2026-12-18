# Building & Packaging Devi

## Prerequisites (Windows 10/11 64-bit)

- **Visual Studio 2022 / 2026** with Desktop development with C++ (`v143` or `v145` MSVC x64 toolset)
- **Windows 10/11 SDK** (tested with `10.0.26100.0`)
- **CMake 3.20+** and **Ninja** (bundled with Visual Studio CMake tools)
- **Qt 6.5+** (`msvc*_64`, tested with `Qt 6.8.3`): `Core`, `Gui`, `Widgets`, `Network`, `Concurrent`, `Sql`, `Svg`, `Quick`, `QuickControls2`, `QuickLayouts`, `QuickDialogs2`, `Test`, `QuickTest`
- **Inno Setup 6** (`iscc.exe`, optional, required only for `Devi-Setup-*.exe`)

## 1. Environment Check & Dependency Setup

```powershell
# Inspect installed tools, Qt 6, MSVC, Windows SDK, and Vanni speech libs
.\scripts\check_env.ps1

# Optional: verify Vanni speech dependencies and install Inno Setup 6 (user scope)
.\scripts\setup_deps.ps1 -InstallInnoSetup
```

## 2. Configure, Build, and Test

```powershell
# Debug build + CTest suite
.\scripts\run_build.ps1 -Config Debug -Test

# Clean Release build + CTest suite
.\scripts\run_build.ps1 -Config Release -Test -Clean
```

Artifacts are generated under `build\debug\` or `build\release\`. Speech DLLs (`whisper.dll`, `ggml.dll`, `ggml-base.dll`, `ggml-cpu.dll`, `portaudio_x64.dll`) are copied automatically next to `Devi.exe`.

## 3. Portable Package & Windows Installer

```powershell
# Build Release, run Release tests, run windeployqt, and produce dist\Devi-v0.1.0-windows-x64.zip
.\scripts\package_portable.ps1

# Build Inno Setup installer dist\Devi-Setup-v0.1.0-x64.exe
.\scripts\build_installer.ps1
```

## 4. Code Signing Requirements

Distributed Windows executables and installers built locally are **unsigned** by default. Before public distribution:
1. Obtain an EV or standard Authenticode code-signing certificate (hardware token / Azure Trusted Signing).
2. Sign `Devi.exe`, any custom DLLs, and `Devi-Setup-v<version>-x64.exe` with `signtool.exe timestamp /fd SHA256 /tr http://timestamp.digicert.com`.
3. Never claim an executable is signed unless `signtool verify /pa` succeeds.
