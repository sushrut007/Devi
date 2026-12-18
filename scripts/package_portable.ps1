<#
.SYNOPSIS
    Builds Release, runs Release tests, deploys Qt + Vanni DLLs, and packages portable ZIP.
#>
[CmdletBinding()]
param(
    [switch]$SkipBuild
)

$ErrorActionPreference = "Stop"
$repoRoot = Split-Path -Parent $PSScriptRoot
$envInfo = & (Join-Path $PSScriptRoot "check_env.ps1") -Quiet

if (-not $SkipBuild) {
    & (Join-Path $PSScriptRoot "run_build.ps1") -Config Release -Test
}

$ver = (Get-Content -Path (Join-Path $repoRoot "VERSION.txt")).Trim()
$distName = "Devi-v$ver-windows-x64"
$distRoot = Join-Path $repoRoot "dist"
$distDir = Join-Path $distRoot $distName
$zipPath = Join-Path $distRoot "$distName.zip"

if (Test-Path $distDir) { Remove-Item -Recurse -Force $distDir }
if (Test-Path $zipPath) { Remove-Item -Force $zipPath }
New-Item -ItemType Directory -Force -Path $distDir | Out-Null

$releaseDir = Join-Path $repoRoot "build\release"
Copy-Item -Path (Join-Path $releaseDir "Devi.exe") -Destination $distDir
foreach ($dll in @("whisper.dll", "ggml.dll", "ggml-base.dll", "ggml-cpu.dll", "portaudio_x64.dll")) {
    $srcDll = Join-Path $releaseDir $dll
    if (Test-Path $srcDll) {
        Copy-Item -Path $srcDll -Destination $distDir
    }
}

$qmlDir = Join-Path $repoRoot "src\ui\qml"
$qtBin = Join-Path $envInfo.QtPrefix "bin"
$origPath = $env:PATH
$env:PATH = "$qtBin;$origPath"
try {
    & $envInfo.WinDeployQt --release --qmldir $qmlDir --no-translations --compiler-runtime (Join-Path $distDir "Devi.exe")
    if ($LASTEXITCODE -ne 0) {
        throw "windeployqt failed with exit code $LASTEXITCODE"
    }
} finally {
    $env:PATH = $origPath
}

foreach ($doc in @("LICENSE", "README.md", "SECURITY.md", "DEPENDENCIES.md")) {
    $p = Join-Path $repoRoot $doc
    if (Test-Path $p) { Copy-Item -Path $p -Destination $distDir }
}
$vanniLic = Join-Path $repoRoot "third_party\vanni_speech\LICENSE_VANNI"
if (Test-Path $vanniLic) { Copy-Item -Path $vanniLic -Destination $distDir }

Write-Host "Creating portable ZIP: $zipPath" -ForegroundColor Cyan
Compress-Archive -Path "$distDir\*" -DestinationPath $zipPath -Force

$zipSize = [math]::Round((Get-Item $zipPath).Length / 1MB, 2)
Write-Host "Portable package created: $zipPath ($zipSize MB)" -ForegroundColor Green
