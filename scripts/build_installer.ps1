<#
.SYNOPSIS
    Compiles the Windows Setup installer using Inno Setup 6 from the portable deployment folder.
#>
[CmdletBinding()]
param()

$ErrorActionPreference = "Stop"
$repoRoot = Split-Path -Parent $PSScriptRoot
$envInfo = & (Join-Path $PSScriptRoot "check_env.ps1") -Quiet

if (-not $envInfo.InnoSetup) {
    throw "Inno Setup (ISCC.exe) not found. Run scripts\setup_deps.ps1 -InstallInnoSetup first."
}

$ver = (Get-Content -Path (Join-Path $repoRoot "VERSION.txt")).Trim()
$distDir = Join-Path $repoRoot "dist\Devi-v$ver-windows-x64"
if (-not (Test-Path (Join-Path $distDir "Devi.exe"))) {
    throw "Portable deployment folder missing at $distDir. Run scripts\package_portable.ps1 first."
}

$iss = Join-Path $repoRoot "packaging\devi.iss"
& $envInfo.InnoSetup "/DMyAppVersion=$ver" $iss
if ($LASTEXITCODE -ne 0) {
    throw "ISCC.exe failed with exit code $LASTEXITCODE"
}

$setupExe = Join-Path $repoRoot "dist\Devi-Setup-v$ver-x64.exe"
$sizeMb = [math]::Round((Get-Item $setupExe).Length / 1MB, 2)
Write-Host "Installer built: $setupExe ($sizeMb MB)" -ForegroundColor Green
