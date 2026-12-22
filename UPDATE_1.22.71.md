# MCST-Watchdog 1.22.71

Includes 1.22.69 account-history/Windows decimal fixes and 1.22.70 shared currency recognition.

## Closed Positions account summaries

Closed Positions previously calculated Today, MTD and Selected date range using the selected chart currency. With EUR selected, the current USD loss was omitted even though Open Positions showed it. The chart currency no longer filters these account-level cards.

All three summary cards use the existing shared `RealizedGroups` calculation, scoped by broker/account and grouped by reported currency. The same calculation supplies Open Positions and Performance History realized summaries. EUR and USD are not converted or added directly together.

Screenshot case:

| Summary | EUR | USD |
| --- | ---: | ---: |
| Today 2026-12-22 | no reported EUR event | -71.24 |
| Month to date | -253.05 | -71.24 |
| Selected year-to-date range | -253.05 | -71.24 |

Today's USD loss is shown even with the EUR chart selected. The chart, contributing-event table, event count and table total remain selected-currency views and are labeled accordingly. Selecting USD shows its contributing trades. The Print/PDF report includes the same three account summaries and both currencies.

Current day/month cards remain independent of the chart's From/To date range. Selected date range uses the displayed loaded range. Changing chart currency within the same account does not change account summary amounts.

## Refresh behavior

Closed Positions reloads stored history when the user returns to the tab. While visible it checks for new stored data or a date change and reloads at most once per 30 seconds. The selected series/month/year page, sorting, scroll position and diagnostic-report mode are preserved during background refresh. Edited/unapplied filters are not automatically applied; the existing changed-filter notice and Refresh / Calculate action remain in use.

## Validation

The new ClosedSummarySyncHarness collects the actual screenshot amounts, runs actual Closed/Open/History panel code and compares realized totals. It checks Today's USD amount, MTD, selected range, switching EUR/USD chart series, visible red loss values, Print/PDF content, refreshed data on tab entry and periodic refresh, sorting/scroll/report mode, and a historical custom range.

Run `Tools/Run-PerformanceValidation.py` for the portable suite. Windows/COM/SQLite providers are substituted in these tests. Native MSVC compilation and live MultiCharts verification are still required. Source package only; no EXE/DLL binaries, installation or publication.
