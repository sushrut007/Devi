<#
.SYNOPSIS
    Prepares Devi dependencies reproducibly (Vanni speech libs + optional Inno Setup user-scope install).
#>
[CmdletBinding()]
param(
    [string]$VanniSource = "D:\Work Space\Repo\Vanni",
    [switch]$InstallInnoSetup
)

$ErrorActionPreference = "Stop"
$repoRoot = Split-Path -Parent $PSScriptRoot
$envInfo = & (Join-Path $PSScriptRoot "check_env.ps1") -Quiet

# Verify or sync Vanni source & speech dependencies into third_party/vanni_speech
$targetVanni = Join-Path $repoRoot "third_party\vanni_speech"
if (-not (Test-Path (Join-Path $targetVanni "third_party\include\whisper.lib"))) {
    if (-not (Test-Path (Join-Path $VanniSource "src\third_party\include\whisper.lib"))) {
        $tempVanni = Join-Path $env:TEMP "devi_research\Vanni"
        if (-not (Test-Path $tempVanni)) {
            Write-Host "Cloning Vanni from https://github.com/sushrut007/Vanni.git ..." -ForegroundColor Cyan
            git clone --depth 1 https://github.com/sushrut007/Vanni.git $tempVanni
            if ($LASTEXITCODE -ne 0) { throw "Failed to clone Vanni repository." }
        }
        $VanniSource = $tempVanni
    }
    Write-Host "Vanni source verified at: $VanniSource" -ForegroundColor Green
}

if ($InstallInnoSetup -and -not $envInfo.InnoSetup) {
    Write-Host "Installing Inno Setup 6 (user scope) via winget..." -ForegroundColor Cyan
    winget install --id JRSoftware.InnoSetup --exact --scope user --silent --accept-package-agreements --accept-source-agreements
    if ($LASTEXITCODE -ne 0) {
        Write-Warning "User-scope Inno Setup install exited with $LASTEXITCODE. You can install manually or run with elevation."
    }
}

& (Join-Path $PSScriptRoot "check_env.ps1") | Out-Null
