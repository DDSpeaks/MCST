# MCST-Watchdog 1.22.32 — embedded performance view

Trading Performance is now a real tab inside the existing dashboard. The history tab strip stays in its original location, below the ten status rows. Opening the tab can increase the main window height within the current monitor work area. The report has its own vertical scrollbar when it does not fit. Monitoring remains active above it.

The view uses Segoe UI, aligned filter controls, three summary areas, a monthly chart with a prominent centered year, and a native virtual event table. Previous/Next year navigates calendar years, including partial first/last years; the Y-axis remains common to the entire selected range. Select a result series by exact broker/profile, account and currency. Dates remain explicit YYYY-MM-DD fields; broker/profile and account filters retain the existing exact-text matching behavior (blank means all).

Clicking a month shows only parsed, non-zero P/L amounts in that exact broker/account/currency/month and cached date range. Columns: original timestamp, instrument, side, quantity and result. The footer is displayed only when exact integer-cent addition reconciles with the bar. Zero-result events, other currencies and unreadable amounts stay in Full report rather than the month table. A zero total formed by cancelling gains and losses still shows those non-zero events. Missing data remains unavailable; overflow withholds the total. The partial-result marker remains visible for excluded unreadable amounts. Reported P/L is not certified net profit or full-month coverage.

Full report / Show events toggles the detailed report in place, retaining the selected month. Save current view... saves exactly the current month or the full report as UTF-8 text. The month table supports instrument/side/time and numeric result sorting. Chart keyboard navigation uses Left/Right/Home/End. Editing filters marks the chart stale until Refresh / Calculate; clicks remain bound to the cached selection.

Last valid dates, broker/profile and account filters, exact result series, visible year and selected month are saved to [TradingPerformance] in the existing Watchdog INI. Changes are debounced and flushed when leaving the tab or closing normally. Invalid unfinished date edits do not replace the last valid range. An unavailable remembered series requires a new selection instead of silently choosing another broker. Keep the existing INI when upgrading. The preview HTML uses separate browser storage, never the application's INI.

## Build and update

This is a source-only test candidate based on 1.22.31. No EXE is included. Open MCST.sln in Visual Studio 2022 with the Desktop development with C++ workload and the Windows SDK. Select Release / x64 and Rebuild Solution. ReleaseDeveloper / x64 is also available for the existing developer build. Run Tools\Validate-Release.ps1 in PowerShell. No Windows/MSVC compiler or native Windows runtime was available in the preparation environment, so this release has not been built or visually tested on Windows.

The native view uses the Windows common-controls list view (Comctl32.lib is linked in both configurations). Keep the existing Bridge V195, compatibility profile, INI files and TradingData folder. This UI change does not require learning MultiCharts again. Replace only the matching Watchdog executable after the Windows build and checks. Do not mix the normal and Developer executable names. The SQLite schema, collection behavior and Bridge code are unchanged.

## Offline interactive companion

Open Preview/MCST_Watchdog_1.22.32_Preview.html in a browser to try the layout and interactions without building Windows code. All accounts, monitoring states and events there are explicitly fictional. It is a companion prototype, not a native Windows screenshot or a connection to MultiCharts. It has no external assets, dependencies or network requests. Try November 2026 (four rows totaling USD 770), June 2026 (zero-valued rows hidden), September 2026 (partial result), and February 2025 (missing data). Browser rendering was not available during preparation; its JavaScript was exercised using a DOM substitute.

## Windows acceptance check

1. Open Trading Performance: no separate window/taskbar item; existing tabs remain at the same position.
2. Resize/maximize and test at the VPS resolution and DPI. Scroll down to the table and total, then back to the filters; all fields and action buttons must remain reachable.
3. Select each real broker/account/currency. Compare month table totals to the selected bar; zero/other-currency/unreadable rows must not appear in the table.
4. Check positive, negative, zero, cancelling gains/losses, missing and partial months. Full report must still expose all stored context.
5. Edit filters without refreshing and confirm the warning. Refresh, change years and series, and verify chart selection and numeric result sort.
6. Save a month and a full report. Close/restart: the last valid dates, filters, exact series, year and month should return. Temporarily choose a range where the remembered series is missing and verify it is not replaced silently.
7. Verify ordinary monitoring, other tabs and email schedules still work. This package does not change order submission or strategy code.
