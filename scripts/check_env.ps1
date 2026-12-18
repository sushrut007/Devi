<#
.SYNOPSIS
    Detects and verifies Windows build, Qt 6, Vanni speech, and packaging dependencies for Devi.
#>
[CmdletBinding()]
param(
    [switch]$Quiet
)

$ErrorActionPreference = "Stop"

function Find-QtPrefix {
    $candidates = @()
    if ($env:CMAKE_PREFIX_PATH) { $candidates += ($env:CMAKE_PREFIX_PATH -split ";") }
    if ($env:QTDIR) { $candidates += $env:QTDIR }
    foreach ($root in @("D:\Qt", "C:\Qt")) {
        if (Test-Path $root) {
            $found = Get-ChildItem -Path $root -Directory -ErrorAction SilentlyContinue |
                Sort-Object Name -Descending |
                ForEach-Object {
                    Get-ChildItem -Path $_.FullName -Directory -Filter "msvc*_64" -ErrorAction SilentlyContinue
                } | Select-Object -ExpandProperty FullName
            $candidates += $found
        }
    }
    foreach ($c in $candidates) {
        if ($c -and (Test-Path (Join-Path $c "lib\cmake\Qt6\Qt6Config.cmake"))) {
            return $c
        }
    }
    return $null
}

function Find-VSInstall {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) {
        $path = & $vswhere -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if ($path) { return $path.Trim() }
    }
    return $null
}

function Find-InnoSetup {
    $cmd = Get-Command iscc.exe -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    foreach ($p in @(
        "${env:LOCALAPPDATA}\Programs\Inno Setup 6\ISCC.exe",
        "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe",
        "${env:ProgramFiles}\Inno Setup 6\ISCC.exe"
    )) {
        if (Test-Path $p) { return $p }
    }
    return $null
}

$repoRoot = Split-Path -Parent $PSScriptRoot
$cmake = (Get-Command cmake.exe -ErrorAction SilentlyContinue).Source
$git = (Get-Command git.exe -ErrorAction SilentlyContinue).Source
$vsPath = Find-VSInstall
$vcvars = if ($vsPath) { Join-Path $vsPath "VC\Auxiliary\Build\vcvars64.bat" } else { $null }
if ($vcvars -and -not (Test-Path $vcvars)) { $vcvars = $null }

$ninja = (Get-Command ninja.exe -ErrorAction SilentlyContinue).Source
if (-not $ninja -and $vsPath) {
    $vsNinja = Join-Path $vsPath "Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe"
    if (Test-Path $vsNinja) { $ninja = $vsNinja }
}

$qtPrefix = Find-QtPrefix
$windeployqt = if ($qtPrefix) { Join-Path $qtPrefix "bin\windeployqt.exe" } else { $null }
if ($windeployqt -and -not (Test-Path $windeployqt)) { $windeployqt = $null }

$iscc = Find-InnoSetup
$vanniDeps = Join-Path $repoRoot "third_party\vanni_speech\third_party\include\whisper.lib"
$externalVanni = "D:\Work Space\Repo\Vanni\src\third_party\include\whisper.lib"

$result = [ordered]@{
    OS64Bit          = [Environment]::Is64BitOperatingSystem
    CMake            = $cmake
    Git              = $git
    VisualStudio     = $vsPath
    VcVars64         = $vcvars
    Ninja            = $ninja
    QtPrefix         = $qtPrefix
    WinDeployQt      = $windeployqt
    InnoSetup        = $iscc
    VendoredVanniLib = if (Test-Path $vanniDeps) { $vanniDeps } else { $null }
    ExternalVanniLib = if (Test-Path $externalVanni) { $externalVanni } else { $null }
}

if (-not $Quiet) {
    Write-Host "=== Devi Environment Check ===" -ForegroundColor Cyan
    foreach ($k in $result.Keys) {
        $v = $result[$k]
        $status = if ($v) { $v } else { "MISSING" }
        $color = if ($v) { "Green" } else { "Yellow" }
        Write-Host ("{0,-18}: {1}" -f $k, $status) -ForegroundColor $color
    }
}

$missingCritical = @()
if (-not $cmake) { $missingCritical += "CMake" }
if (-not $vcvars) { $missingCritical += "MSVC vcvars64.bat" }
if (-not $ninja) { $missingCritical += "Ninja" }
if (-not $qtPrefix) { $missingCritical += "Qt 6 (msvc*_64)" }

if ($missingCritical.Count -gt 0) {
    Write-Error ("Missing critical build prerequisites: " + ($missingCritical -join ", "))
    exit 1
}

return [pscustomobject]$result
