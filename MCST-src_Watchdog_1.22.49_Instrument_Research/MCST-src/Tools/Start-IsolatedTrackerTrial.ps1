param([Parameter(Mandatory=$true)][string]$MultiChartsExe,
      [Parameter(Mandatory=$true)][string]$TrackerDll,
      [Parameter(Mandatory=$true)][string]$BridgeDirectory,
      [Parameter(Mandatory=$true)][string]$WatchdogExe,
      [switch]$ConfirmOfflineDisposableVM)
$ErrorActionPreference = 'Stop'
if (-not $ConfirmOfflineDisposableVM) { throw 'Explicit disposable offline VM confirmation required.' }
if (Get-Process -Name MultiCharts,MultiCharts64,MCST-Watchdog -ErrorAction SilentlyContinue) { throw 'Close all MultiCharts and Watchdog processes in the test VM first.' }
if (Get-NetAdapter | Where-Object Status -eq 'Up') { throw 'Disable network adapters in the disposable test VM first.' }
foreach ($p in @($MultiChartsExe,$TrackerDll,$WatchdogExe)) { if (-not (Test-Path -LiteralPath $p -PathType Leaf)) { throw "Missing file: $p" } }
$ini = Join-Path $BridgeDirectory 'MCST-Compatibility.ini'
if (Test-Path -LiteralPath $ini) { throw 'Existing compatibility database will not be overwritten.' }
& python (Join-Path $PSScriptRoot 'Prepare-IsolatedTrackerTrial.py') $TrackerDll --ini $ini --confirm-offline-vm
if ($LASTEXITCODE -ne 0) { throw 'Trial profile preparation failed.' }
$old = $env:MCST_ISOLATED_TRACKER_TEST
try {
    $env:MCST_ISOLATED_TRACKER_TEST = 'NO_LIVE_TRADING_TEST_VM'
    Start-Process -FilePath $MultiChartsExe
    Start-Process -FilePath $WatchdogExe
} finally { $env:MCST_ISOLATED_TRACKER_TEST = $old }
Write-Host 'Trial launched. Open Tracker in MultiCharts and compare visible rows with Watchdog. No production promotion.'
