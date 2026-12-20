# 1.22.47 currency conversion diagnostic candidate

Based on 1.22.46. No production P/L calculation changes. The existing host indicator calls convert_currency and passes its result into a new DLL diagnostic export. This does NOT yet test a Watchdog-originated IPC request or enable production conversion. Existing pipe protocol V2 is unchanged. Bridge V195 has an additive diagnostic export in this candidate; rebuild and deploy its DLL together with the host source.

## Procedure

1. Keep the existing DLL and indicator source as backups. Rebuild Release|x64 on Windows and run Tools/Validate-Release.ps1. This package has no rebuilt binaries.
2. Test in an isolated MultiCharts instance with no live strategies. Stop that instance before replacing its DLL; never overwrite a DLL loaded by live trading.
3. Deploy the rebuilt MCST-TrackerBridge.dll at C:\MCExtras\MCST-TrackerBridge.dll in that test environment.
4. Replace the contents of the existing DD_MCTrackerBridgeHost indicator using PowerLanguage/MCST_Tracker_Bridge_Host.txt and compile it. Do not add a second host. If convert_currency/codeUSD/codeEUR is rejected in an indicator, capture the complete compiler error. False input cannot bypass compiler restrictions. Restore the supplied Stable_Backup source if necessary.
5. On one ordinary chart set RunCurrencyConversionTest=True. The first last-bar calculation makes one attempt per calculation session. Reloading/recalculating may start a new session. No timer was added; a closed market may require chart recalculation.
6. Inspect C:\Temp\MCST-CurrencyTest-<PID>.txt and the PowerLanguage output. Stage 1 proves entry into the DLL before the call; stage 2 proves the function returned through the DLL. Each attempt replaces that process's prior diagnostic file. A missing stage 2 means the call did not complete; inspect MC errors. Missing file means check DLL loading, export and folder permissions.
7. Return RunCurrencyConversionTest=False after capture. Send the report and any compilation/runtime errors for analysis.

## Meaning and limits

The amount is fixed at 100 USD, target EUR. Implied rate is returned EUR / 100. A finite positive return is only a sanity check, not independently verified correctness. Requested DateTime is the last chart bar's date/time, not necessarily wall-clock time. No actual FX quote timestamp is available here, and freshness remains UNKNOWN. Validate the returned amount separately against MultiCharts at the same requested date before production use.

Source: https://www.multicharts.com/trading-software/index.php?title=PMM_Keywords
The documented command is associated with Portfolio Trader; regular-chart indicator availability is explicitly the experiment, not a confirmed capability.

## Rollback

Restore the original DLL and MCST_Tracker_Bridge_Host_Stable_Backup.txt into the same indicator after stopping the isolated instance. Watchdog P/L and instrument point-value inference are outside this diagnostic's scope.
