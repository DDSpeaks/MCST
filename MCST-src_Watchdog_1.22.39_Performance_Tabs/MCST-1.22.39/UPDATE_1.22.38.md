# MCST-Watchdog 1.22.38 — attached tab divider and colored P/L labels

The full-width gray etched divider now touches the bottom of all history-tab buttons. A 16 logical-pixel gap above the buttons separates them from System Status. The groove is 8 logical pixels high at 96 DPI (approximately 2 mm), scaled with display DPI. Painting and the embedded report panel use the same content rectangle, so the panel cannot cover the groove during resize or tab changes.

Each monthly chart bar now shows a signed P/L amount in green for a profit and red for a loss. Positive labels remain above bars and negative labels below bars. Zero values stay neutral, missing values stay gray, and partial-month markers are retained. The labels use the selected currency series and existing amounts; calculations are unchanged.

The offline HTML companion includes both visual changes and keeps the existing interactive examples and stored choices.

## Build and update

Source-only candidate based on 1.22.37. Open MCST.sln in Visual Studio 2022 and rebuild Release / x64 (or the matching existing ReleaseDeveloper / x64 build). Run Tools\Validate-Release.ps1. No EXE is included.

Keep Bridge V195, INI files, compatibility profile and TradingData. Existing broker/date preferences, Show all rows, diagnostic-report return and ordinary-window-size restoration remain in place.

## Windows acceptance checks

1. On Latest Activity and Latest Emails, confirm a clear gap above the tabs and a full-width inset divider directly below them.
2. Enter Trading Performance, resize the window and switch tabs. Confirm the divider stays attached and the report starts below it. Check normal and high-DPI/RDP displays.
3. Select a year/currency with positive and negative months. Confirm positive amounts are green above the bars and negative amounts red below them; month and axis labels retain their usual colors.
4. Check zero, unavailable and partial months. Confirm selecting a bar still shows the same contributing trades and total.
5. Confirm Show all rows, Return to trade table, saved selections and restoration of the ordinary window size when leaving reports.

Automated checks use Win32/GDI/SQLite or DOM substitutes. A native Windows/MSVC build and visual acceptance test are still required. The HTML illustrates layout and cannot verify native window sizing.
