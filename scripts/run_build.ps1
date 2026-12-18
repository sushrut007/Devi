<#
.SYNOPSIS
    Configures, builds, and optionally tests Devi using Visual Studio vcvars64 + Ninja + Qt6.
#>
[CmdletBinding()]
param(
    [ValidateSet("Debug", "Release")]
    [string]$Config = "Debug",
    [switch]$Test,
    [switch]$Clean
)

$ErrorActionPreference = "Stop"
$repoRoot = Split-Path -Parent $PSScriptRoot
$envInfo = & (Join-Path $PSScriptRoot "check_env.ps1") -Quiet

$preset = if ($Config -eq "Release") { "windows-msvc-release" } else { "windows-msvc-debug" }
$buildDir = Join-Path $repoRoot ("build\" + $Config.ToLowerInvariant())

if ($Clean -and (Test-Path $buildDir)) {
    Remove-Item -Recurse -Force $buildDir
}

$ninjaDir = Split-Path -Parent $envInfo.Ninja
$qtBin = Join-Path $envInfo.QtPrefix "bin"

$cmdParts = @(
    "call `"$($envInfo.VcVars64)`" >nul",
    "set `"PATH=$ninjaDir;$qtBin;%PATH%`"",
    "set `"CMAKE_PREFIX_PATH=$($envInfo.QtPrefix)`"",
    "cmake --preset $preset",
    "if %errorlevel% neq 0 exit /b %errorlevel%",
    "cmake --build --preset $preset",
    "if %errorlevel% neq 0 exit /b %errorlevel%"
)
if ($Test) {
    $cmdParts += "ctest --preset $preset --output-on-failure"
    $cmdParts += "if %errorlevel% neq 0 exit /b %errorlevel%"
}

$batchCmd = "@echo off`r`n" + ($cmdParts -join "`r`n") + "`r`n"
$tempBat = Join-Path $env:TEMP ("devi_build_" + [guid]::NewGuid().ToString("N") + ".cmd")
Set-Content -Path $tempBat -Value $batchCmd -Encoding ASCII

Push-Location $repoRoot
try {
    & cmd.exe /c "`"$tempBat`""
    if ($LASTEXITCODE -ne 0) {
        throw "Build/Test failed with exit code $LASTEXITCODE"
    }
} finally {
    Pop-Location
    Remove-Item -Path $tempBat -Force -ErrorAction SilentlyContinue
}
