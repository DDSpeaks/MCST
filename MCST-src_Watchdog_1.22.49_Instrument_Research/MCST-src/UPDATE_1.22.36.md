# MCST-Watchdog 1.22.36 — diagnostic report rendering and return to trades

Replaces the ambiguous Full report / Show events button labels with Show diagnostic report / Return to trade table. In diagnostic mode an additional Return to trade table button appears beside the detail heading, directly above the report. It shares the row occupied by Show all rows in the normal trade view. The wider toolbar button accommodates both labels.

Return explicitly selects the trade view rather than toggling an unspecified state. It preserves the selected month, broker/account/currency series, filtered rows, sorting, totals and Show all rows preference. It brings the detail heading back into view and moves keyboard focus to the trade table. Opening diagnostics moves focus to the report. The diagnostic report remains available for checking all selected history, excluded data and account snapshots; Save current view... continues to export whichever view is selected.

## Rendering change

The read-only native EDIT report control was receiving the generic transparent text-background setup used by static labels. It now receives an opaque background, matching system foreground/background colors and the corresponding system background brush. Other labels retain their existing drawing behavior. Both alternative child controls are invalidated with background erasure when switching views. The report uses its own Consolas font for consistent line layout, with normal font cleanup on destruction.

This targets the reported text-overlap/scroll repaint symptoms. A native Windows reproduction and visual verification were not available during preparation, so disappearance of the scrolling artifact still requires confirmation on the user's Windows system. The automated test verifies the actual report color handler and repeated view switches, not native edit-control pixels.

Windows documentation for the read-only edit paint notification:
https://learn.microsoft.com/en-us/windows/win32/controls/wm-ctlcolorstatic

## Build and update

Source-only candidate based on 1.22.35. No EXE is included. Open MCST.sln in Visual Studio 2022 and rebuild Release / x64 (or the matching existing ReleaseDeveloper / x64 build). Run Tools\Validate-Release.ps1 and verify Windows behavior.

Keep Bridge V195, INI files, compatibility profile and TradingData. This update changes only the diagnostic report presentation/navigation and version labels. Trade calculations, Side/Entry resolution, filters, stored preferences and collection are unchanged.

## Windows acceptance check

1. Select a month and optionally sort the trades. Open Show diagnostic report. Confirm the toolbar label becomes Return to trade table and the extra return button appears above the report.
2. Scroll the report vertically and horizontally through a long report, reverse direction, drag its scrollbar thumb, and resize the main window. Text should remain clean and readable. This is the required native rendering check.
3. Press either Return to trade table button. Confirm the text disappears and the same month's trade table, sorting and total return. Repeat several times.
4. Check Show all rows both on and off, a small VPS viewport and the actual RDP/DPI settings. Return must keep that choice.
5. Save a diagnostic report and a month table. Confirm export still matches the current view.

## Offline companion

Preview/MCST_Watchdog_1.22.36_Preview.html illustrates the new labels and dedicated return button using fictional data. Its text report has explicit opaque colors and line spacing. It is not a native Windows reproduction of the reported issue. Its interaction tests use a DOM substitute; browser pixel rendering was not tested.
