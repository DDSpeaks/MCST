# MCST-Watchdog 1.22.35 — Show all rows

Adds a Show all rows checkbox to the right of the month-event table heading. It applies to the contributing rows of the selected month; it does not change filters or include other months, excluded rows or zero-P/L events.

When enabled, the native table expands using the actual list-view row and header heights. The program enlarges the main window vertically if needed, within the current monitor work area. It preserves width and leaves an already maximized window maximized. The chart keeps its compact height so the new space is available to the rows. The table and total are brought into view.

A physical screen cannot display an unlimited number of rows simultaneously. When the report cannot fit, all rows remain expanded and the report itself scrolls. Extremely large row counts use a safe control-height limit and retain the table's native scrolling rather than overflowing Windows coordinates. Turning the option off restores the compact table; it leaves the enlarged main-window size in place. Empty tables do not enlarge the main window. The option is hidden in Full report, and returning to events restores it.

## Remembering the selection

The choice is saved immediately under [TradingPerformance] show_all_rows=true/false in the existing Watchdog INI. Older INI files default to false. Both checked and unchecked states are restored next time the performance panel opens, including after a restart. This choice is also saved if a date field currently contains an unfinished edit; the last valid date range stays intact.

## Build and update

Source-only candidate based on 1.22.34. No EXE is included. Open MCST.sln in Visual Studio 2022 and rebuild Release / x64 (or the matching existing ReleaseDeveloper / x64 build). Run Tools\Validate-Release.ps1 and verify Windows behavior. Native Windows/MSVC and visual rendering checks were not available during preparation.

Keep the existing Bridge V195, INI files, compatibility profile and TradingData. This change adds one UI preference and does not change trade metadata reconstruction, monthly P/L, collection, the database or order handling.

## Preview and acceptance

Open Preview/MCST_Watchdog_1.22.35_Preview.html for an offline illustrative companion. January 2026 has a longer fictional example table. The HTML expands its report area within the browser page; it cannot resize your browser's operating-system window. Browser preferences are separate from the native INI.

On Windows, try few and many rows; toggle the checkbox off/on; switch months and Full report; resize/maximize; test the VPS display size and DPI; close/restart and check both saved states. The native component tests exercise the real checkbox, persistence, list layout, work-area size limit, scrolling, 125% DPI and large-count guard through substituted Win32 calls. They do not prove native pixel rendering.
