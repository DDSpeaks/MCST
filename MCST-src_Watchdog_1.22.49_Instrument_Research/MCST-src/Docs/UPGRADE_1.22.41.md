# MCST-Watchdog 1.22.41 — independent report printing and PDF

Source-only candidate based on 1.22.40. Adds **Print / PDF...** at the top of Closed Trades and Open Positions. No strategy, trading logic, Bridge or protocol changes.

## Use

1. Select the tab, broker/account/currency and the report data you want. In Closed Trades apply edited filters with Refresh / Calculate and select the year/month. In Open Positions wait for the desired fresh snapshot and choose the history period.
2. Press **Print / PDF...**. Watchdog creates a frozen standalone HTML/SVG report and opens it with the Windows default HTML application (normally your browser). The report is independent of the other tab and of later monitoring updates.
3. In the preview press **Print / Save as PDF**, or use Ctrl+P. Select a physical printer, Microsoft Print to PDF or the browser's Save as PDF destination. Keep landscape orientation for readable charts. The destination dialog controls paper size, copies, page selection and PDF filename.

This opens a browser print preview rather than invoking the printer directly from the Win32 panel. Microsoft Print to PDF must be installed/enabled when using that Windows destination; browsers offering their own Save as PDF can use that instead. Cancelling leaves monitoring unchanged. If HTML opening fails, Watchdog shows the saved report path so it can be opened manually.

## Report content

**Closed Trades:** exact calculated broker/account/currency and date range, current-day/month reported totals, the displayed year's monthly chart, every contributing trade row for the selected month in the current sort order, and the reconciled month total. All selected-month rows print regardless of Show all rows or scroll position. Other years/months are not silently included; select them and print separately when required. An unapplied filter edit is identified; the report uses the last calculated data. Even if diagnostic text is visible, the print action produces the standard trade report; the existing text export still saves diagnostic text.

**Open Positions:** selected scope, capture/source timestamps, four summary cards, current/stop totals, all positions' paired bars (additional groups are included even when not on the visible chart page), complete position table including stop price and provenance, and stored P/L history for the selected snapshot period. Missing/partial values, log estimates, currency distinctions and unverified realized-history semantics remain explicit.

Reports do not include the top System Status dashboard or the other tab. They are data-driven reports, not screenshots, so hidden scroll content is retained. Tables span pages with repeated headings. Charts are SVG and avoid page breaks inside a chart. Solid/hatched bars and signed amounts remain distinguishable on monochrome printers. Browser-specific page layout still needs actual Windows printer/PDF verification.

## Files and privacy

Reports are saved locally in TradingData\PrintReports with distinct timestamped names. They contain account/position information and remain until removed by the user. There are no external scripts, fonts, images or network fetches in the generated report. Source text is HTML-escaped. Opening/printing a report does not send emails or change trading/strategy data.

## Validation and build

Portable tests cover generated markup, escaping, all table rows and all bar groups; actual Closed/Open report builders and button handlers; preservation of filters, month/sort state; report-file generation and default-browser launch dispatch. Win32 shell launch is substituted in tests. Existing performance, log, SQLite and preview checks remain included.

Build MCST.sln in Visual Studio 2022 Release / x64 (or the matching existing ReleaseDeveloper / x64), then run Tools\Validate-Release.ps1. Keep the existing INI, TradingData, compatibility profiles and Bridge V195. No executable is included. Native MSVC compilation, actual default-browser rendering and physical-printer/Microsoft Print to PDF output have not been tested here.
