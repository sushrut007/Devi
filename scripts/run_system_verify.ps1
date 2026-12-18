<#
.SYNOPSIS
    Executes real-process system lifecycle and resource measurements on Devi.exe.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$ExePath,
    [switch]$SanitizedPath
)

$ErrorActionPreference = "Stop"

$tmpData = Join-Path $env:TEMP ("devi_sys_" + [guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Force -Path $tmpData | Out-Null

$origPath = $env:PATH
$origData = $env:DEVI_DATA_DIR
$env:DEVI_DATA_DIR = $tmpData

if ($SanitizedPath) {
    $env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
} else {
    $envInfo = & (Join-Path $PSScriptRoot "check_env.ps1") -Quiet
    $qtBin = Join-Path $envInfo.QtPrefix "bin"
    $env:PATH = "$qtBin;$origPath"
}

try {
    # 1. Smoke-exit lifecycle & log check
    $sw = [Diagnostics.Stopwatch]::StartNew()
    $pSmoke = Start-Process -FilePath $ExePath -ArgumentList "--smoke-exit" -Wait -PassThru
    $sw.Stop()
    if ($pSmoke.ExitCode -ne 0) {
        throw "Smoke-exit failed with code $($pSmoke.ExitCode)"
    }

    # 2. Idle resource measurement & SingleInstanceGuard second-instance test
    $pLive = Start-Process -FilePath $ExePath -ArgumentList "--minimized" -PassThru
    Start-Sleep -Seconds 2
    $pLive.Refresh()
    if ($pLive.HasExited) {
        throw "Live instance exited unexpectedly with code $($pLive.ExitCode)"
    }

    $cpuStart = $pLive.TotalProcessorTime.TotalMilliseconds
    Start-Sleep -Seconds 2
    $pLive.Refresh()
    $cpuEnd = $pLive.TotalProcessorTime.TotalMilliseconds
    $idleCpuPct = [math]::Round((($cpuEnd - $cpuStart) / 2000.0) / [Environment]::ProcessorCount * 100.0, 2)
    $wsMb = [math]::Round($pLive.WorkingSet64 / 1MB, 2)
    $privMb = [math]::Round($pLive.PrivateMemorySize64 / 1MB, 2)

    # Second instance check
    $pSecond = Start-Process -FilePath $ExePath -Wait -PassThru
    if ($pSecond.ExitCode -ne 0) {
        throw "Second instance exited with $($pSecond.ExitCode) instead of 0"
    }

    $pLive.CloseMainWindow() | Out-Null
    Stop-Process -Id $pLive.Id -Force -ErrorAction SilentlyContinue

    $logFile = Join-Path $tmpData "logs\devi.log"
    if (-not (Test-Path $logFile)) {
        throw "Missing expected devi.log at $logFile"
    }
    $logLines = Get-Content $logFile

    Write-Host "=== Devi System & Resource Verification ===" -ForegroundColor Cyan
    Write-Host "Executable          : $ExePath"
    Write-Host "Sanitized PATH      : $SanitizedPath"
    Write-Host "Smoke Start+Exit ms : $($sw.ElapsedMilliseconds) ms (includes 450ms smoke timer)"
    Write-Host "Idle Working Set    : $wsMb MB"
    Write-Host "Idle Private Memory : $privMb MB"
    Write-Host "Idle CPU (2s window): $idleCpuPct %"
    Write-Host "Second Instance RC  : $($pSecond.ExitCode)"
    Write-Host "Log Lines Recorded  : $($logLines.Count)"
    $logLines | ForEach-Object { Write-Host "  $_" }
} finally {
    $env:PATH = $origPath
    if ($null -ne $origData) { $env:DEVI_DATA_DIR = $origData } else { Remove-Item Env:DEVI_DATA_DIR -ErrorAction SilentlyContinue }
    Remove-Item -Recurse -Force $tmpData -ErrorAction SilentlyContinue
}
