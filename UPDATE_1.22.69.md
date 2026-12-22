# MCST-Watchdog 1.22.69

## Current account totals

Performance History's Year/Month cards and summary now retain every reported currency for the selected broker/account. The currency selector controls the charts; it no longer hides a different currency's realized losses from the summary. EUR and USD are shown separately because this release does not introduce historical FX conversion.

Current open/combined/stop summaries use the same live position read as Open Positions. Stored observations remain historical chart data and cannot supply current open profit. The live read must be no more than one minute old and must identify the account. Failed/missing reads are unavailable; a confirmed empty position list contributes zero open P/L. Without native realized evidence the combined result remains unavailable. Closed periods show realized results only. Summary printing retains separate currency lines.

Screenshot regression, with unchanged example inputs:

| Metric | EUR | USD |
| --- | ---: | ---: |
| Realized this month | -253.05 | -71.24 |
| Open now | 0.00 | -4.45 |
| Month realized + open | -253.05 | -75.69 |

The old EUR +171.56 historical sample must never improve this current total. No currency conversion or direct addition of EUR and USD is performed.

## Windows decimal separator

Generated display/print amounts and chart labels read `GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_SDECIMAL)` including the Windows user's override. For comma settings, -253.05 displays as -253,05. A failed query falls back to a dot. The setting is queried on formatting, so subsequent repainting uses a changed Windows setting.

Original MultiCharts text and input parsing are unchanged. SQLite samples, CSV data and SVG coordinate values retain invariant formatting. Generated entry values and the status report's generated decimal values also use the user's decimal separator.

## Build and verification

Use the existing Visual Studio 2022 solution/build workflow. This is a source package; no Windows EXE/DLL binaries are included. Portable tests include the exact two-currency regression, fresh/stale/flat/failed position reads, closed months, linked charts, printing, and mocked Windows locale queries. Native MSVC compilation and a live Windows/MultiCharts check remain required.

On Windows verify both tabs for the same broker/account, then verify comma and dot user settings. Historical charts intentionally retain their selected-currency observations; their end point is not the current account total.
