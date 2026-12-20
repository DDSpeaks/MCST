# MCST-Watchdog 1.22.37 — restore normal window size outside reports

The main window now remembers its placement immediately before entering Trading Performance. On leaving that tab for Latest Activity, Latest Emails, or Developer Tools when available, it restores the original size, position and normal/maximized state. Switching between the other tabs does not change window size.

The snapshot is taken before the existing report-tab enlargement. Later Show all rows auto-fit or manual report resizing does not replace it. The report panel is hidden before restoring placement, so a queued report-fit message cannot enlarge the ordinary view again. Returning from diagnostic text to the trade table stays inside Trading Performance and keeps the larger report size.

Closing the application while Trading Performance is active saves the remembered ordinary placement to the existing INI, rather than saving temporary report growth as the next startup size. No new settings or database fields are added.

The restored size is the size in use just before entering the report tab. If an older version already saved an enlarged normal startup size, resize Latest Activity or Latest Emails once to the desired ordinary size; that becomes the baseline for the next report visit. This update cannot reconstruct a normal size that a preceding version did not retain.

## Build and update

Source-only candidate based on 1.22.36. No EXE is included. Open MCST.sln in Visual Studio 2022 and rebuild Release / x64 (or the matching existing ReleaseDeveloper / x64 build). Run Tools\Validate-Release.ps1 and verify Windows behavior.

Keep Bridge V195, INI files, compatibility profile and TradingData. Diagnostic rendering, return-to-table controls, Show all rows preference, trade metadata and calculations are unchanged.

## Acceptance checks

1. On Latest Activity, choose a normal window size/position. Enter Trading Performance and let it enlarge. Switch to Latest Emails: the original placement should return.
2. Repeat from Emails to Trading Performance and back to Activity. Resize the report manually or enable Show all rows; leaving must still restore the earlier ordinary placement.
3. Resize an ordinary tab, enter/leave again and confirm that the new normal size is used rather than an older snapshot.
4. Begin maximized, enter reports, optionally change report size and leave. The original maximized state and its restore rectangle should return.
5. Close while on Trading Performance. Restart and confirm the ordinary startup placement is restored. Check actual VPS/RDP and multiple-monitor behavior.

The offline companion Preview/MCST_Watchdog_1.22.37_Preview.html uses browser-page layout to illustrate compact and report views; it cannot test native operating-system window placement.
