# Performance tabs validation

From the source root, with Python 3, Node and g++ available:

```sh
python3 Tools/Run-PerformanceValidation.py
```

This compiles the production policy/model, production Orders UIA adapter with a COM provider substitute, real collection/panel code with Win32/SQLite dispatch substitutes, shared tab layout, normal-window placement and history/entry/chart regression suites. SQLite statements also run against real Python SQLite databases; preview JavaScript runs with a substituted DOM. The Orders test suppresses misleading-indentation warnings from the pre-existing compact fallback helper, while other warnings are errors. These tests are not a native Windows build or pixel validation.

## Native Windows acceptance

1. Rebuild MCST.sln Release / x64 and ReleaseDeveloper / x64 with Visual Studio 2022. Run Tools\Validate-Release.ps1. Do not publish binaries before successful native verification.
2. Confirm Activity/Emails, monitoring, compatibility profiles and the existing Bridge operate as before. Verify four report/history tab positions, and Developer tab separation at the minimum width and high DPI.
3. In Closed Trades, check gray summary background, four cards and two inner grooves. Confirm year paging, bar selection, contributing rows, Side/Entry, sorting, saved filters, Show all rows and diagnostic-report return.
4. Enter Open Positions. Check stored exact account/currency selection, fresh current P/L, no FX mixing, full/partial stop results and protection explanations. Follow UPDATE_1.22.39.md for Orders columns and instrument verification. Compare Long, Short and contract multiplier examples to MC. Confirm unsupported grids give Unavailable without disrupting monitoring.
5. Test multiple independent stops, OCO stop/target pairs, duplicate and cancelled/rejected/partially filled orders. Missing stops, partial/excess coverage, alternative stops within one OCO group and stop-limit orders must not claim complete protection.
6. Verify paired positive/negative/zero/unavailable bars and amounts. With over six positions, page bars and check totals/table still include every selected position. Check table and report vertical scrolling, keyboard focus visibility and instrument-settings editing.
7. Collect several minutes, restart and verify one saved sample per minute/scope, retained history, period/custom dates and saved instrument terms. The green combined value equals stored reported realized MTD plus open P/L. Test missing values, gaps and a month boundary. An empty historical range must not draw a fictional flat-zero curve.
8. Check both report tabs enlarge the window, switching between them retains the same ordinary baseline, leaving either restores it, and closing on either saves the ordinary startup size. Repeat maximized and over RDP/multiple monitors.
9. On a copied database/INI, test unwritable files: no silent successful preference save or invented live result. Existing monitoring should continue.

The offline companion shows only fictional data and can simulate one missing stop. Browser layout/pixel rendering and native DPI/RDP visuals were not tested in this environment.
