# 1.22.85 / Bridge V206

Automatic native layout discovery and guarded isolated validation. See CHANGELOG_1.22.85.md.

# 1.22.84 / Bridge V205

Unified isolated chart/account/position telemetry candidate; see CHANGELOG_1.22.84.md and TESTI_1.22.84.txt.

# 1.22.83 / Bridge V204

See CHANGELOG_1.22.83.md. Research-only UIA/MSAA collection; fail-closed unknown Tracker/Charting.

# 1.22.82 — 2026-12-26

MC17.3 exact-code-gated passive count research (V203). See CHANGELOG_1.22.82.md.

# 1.22.79 — 2026-12-26

Passive unknown-build Tracker research (V200); no guessed calls or profile authorization. See CHANGELOG_1.22.79.md.

# 1.22.76 — 2026-12-24

- Independent ECB daily-reference FX worker, persistent provenance, retained Legacy MC historical data and last-known cache.
- Metadata-only Bridge Host; no active MC FX requests; reporting-only stop estimates.
- Native WinHTTP/PowerLanguage acceptance pending.

## 1.22.68 (Windows verification pending)

- Sign-based history card and summary colors; colored monetary print cells and cards. Preserve curve identity colors. Compact protection labels with full detail on click and print. Existing stop, history, sorting and settings policies retained.

## 1.22.67 (Windows verification pending)

- Restore position P/L labels to individual bar tips on screen and Print/PDF. Stagger nearby labels with connectors when needed. Retain ten positions per page and alphabetical ordering. No trading, FX, DB or Bridge change.

## 1.22.66 (Windows verification pending)

- Show up to ten alphabetical open-position groups per chart page; adapt paired bar widths to available space. Compact value rows keep labels separate, with ticker below. Same sorted position data used by the table, chart and Print/PDF; print groups ten per page. No trading, FX, DB or Bridge change.

## 1.22.65 (Windows verification pending)

- Fix Bridge stop estimates: validation records typed candidate evidence independent of the warning label. Sent, Submitted, Working, Accepted and Partially filled stop-market candidates may contribute estimates, with unverified warnings retained. Terminal/rejected, duplicate/conflicting, quantity mismatch and missing metadata/currency safeguards remain. The same calculation supplies live display and complete historical stop samples.
- Format parsed report prices and quantities using decimal dots, preserving precision and raw broker/DB identity. Entry-price decimal evidence from the stop price resolves single-separator ambiguity where supported. Ambiguous source text is retained rather than guessed. Applies to Closed/Open report table display and their print paths; history monetary output already uses invariant cents formatting.
- Use rounded axis ranges and emphasized zero lines for position bars and print. Expand Open Positions table for up to 20 positions and shift history chart accordingly; reset scroll when reopening. Show stop-estimate coverage and warn when the current history period's last sample is over 15 minutes old or absent (weekends may trigger the warning).
- Existing clipped-cell detail pop-up remains. Detailed diagnostic wording is unchanged. No historical stop backfill, new FX conversion, DB schema change, trading change, or Tracker Bridge V198 change.

## 1.22.64 (Windows verification pending)

- Open Positions **Month to date** and **Performance History** modes now both use the same Performance History broker/account/native currency and optional curve visibility. MTD always selects the current calendar month; linked mode selects the month shown in Performance History. Today and Custom range retain their independent live-table scope. Date edit fields are visible only for Custom range. Live positions remain independently selectable.
- Both calendar-month views use a canonical scoped monthly snapshot, a common builder and the same five-curve trace/axis policies. The snapshot is invalidated on storage collection and refreshed on manual refresh and tab entry. The active selection is shared in memory even if INI writes fail; persistence errors are indicated.
- Other-currency nonzero closed events are identified separately by currency and count. No implicit FX conversion: known native-currency subtotals are marked partial; an unqualified zero or old zero sample does not establish a native realized result when the only known nonzero P/L is foreign. Raw open P/L remains available in the summary even when combined/stop totals are unavailable.
- Correct native money interpretation consistently in all report paths, including bare dollar signs per the existing USD default. Keep original Position History records unchanged; the stored P/L string is part of the existing event identity. No currency is relabeled, no historical FX rates are invented, and no existing rows are deleted or rewritten.
- Regression cases cover the EUR/USD mismatch in both month modes, optional curves, scope changes, failed preferences, new samples, native/foreign-only P/L and raw database event identity. Tracker Bridge V198 and database schema unchanged. PowerLanguage currency-service research is deferred.

## 1.22.63 (Windows verification pending)

- Open Positions P/L history defaults to the new **Performance History** linked mode. It follows the last valid Performance History broker, account, currency, year, month and optional curve selections, independent of the current open-position table's live scope. The chart and print explicitly identify their own scope. Both use the same calendar-month interval, observations, five curve values and axis range. Today, Month to date and Custom range remain independently selectable. Existing custom dates are retained, but the first upgrade defaults to linked mode; subsequent user choices persist.
- Share fallback scope selection and axis policy. Use calendar-day ticks in the linked chart. Update the linked series when changing tabs and on normal refresh; no synthetic history or FX mixing.
- Persist newly observed complete stop P/L estimates from the same Bridge-derived, unverified estimate calculation used on the live screen, with existing stop-ambiguity and missing-data safeguards. Old missing stop observations are not backfilled. No schema or Bridge changes.
- Added regression coverage for different USD/EUR series, a previously saved custom range, calendar-month boundaries, five curve values, matched axes/traces, selection changes, print scope, independent custom opt-out, and storing/cancelling Bridge stop estimates.

## 1.22.62 (Windows verification pending)

- Use Closed Positions' font roles in all three report tabs: Segoe UI 10 pt normal, 11 pt semibold headings and 17 pt semibold amount cards. Use the same measured compact fallback; multi-currency rows remain compact.
- Open Positions P/L history now shares the same scoped SQL input, closed-event/sample merge, curve traces, currency isolation, axis rounding and colours as Performance History. Print/PDF uses the same calculated history.
- Month-to-date uses the same calendar-month interval as Performance History. Today/custom views preserve the MTD basis and display only the selected date window; custom ranges break at calendar-month boundaries.
- Read all observations before display pixel reduction; refresh historical series at minute cadence on automatic updates (manual refresh and scope/range changes reload immediately).
- No database schema, trading logic or Tracker Bridge V198 changes. No fabricated open/stop samples. Native Windows compilation and the customer database remain to be verified.

## 1.22.61 (Windows verification pending)

- Fix history summaries after a closed-only event; preserve last sample timestamp and missing values.
- Restore reported subtotal before first event, skip non-sample events in open traces, draw green above peak, use rounded axes and stronger zero line.
- Add per-curve usable sample counts. No schema or Bridge changes.

## 1.22.60 (Windows verification pending)

- Performance History merges stored reported Position History events with open/stop samples; old accounts can show realized history without samples.
- Closed periods show only realized totals in cards/summary; historical combined and stop curves remain.
- Excluded rows, date-only events and fallback counts are reported. No database reset or schema change.
- Reported P/L is provisional; no FX conversion or synthetic open history.

## 1.22.59 (development / Windows verification pending)

- Centered history card captions, stacked options, wider history tab, six cards, month names, summary and legend, visible isolated samples.
- Added history print preview and CSV export, account discovery from available order identities, periodic refresh.
- Bridge V198 unchanged.

## 1.22.58 preview 2
- Reuse existing detail popup for clipped Open and Closed Positions cells.
- Optional High Water Mark and Drawdown lines in history.
- Still a preview: full mockup, separate selectors, history preferences, zoom, export and print remain incomplete.

## 1.22.58 preview
- Embedded annual/monthly history, stop estimate line, closed positions label, historical scope choices, tab icons.
- Remaining: full mockup layout, separate selectors, persistent history preferences, drawdown, zoom, export and print for new panel.

# MCST-Watchdog 1.22.57 / Tracker Bridge V198 unchanged

MSVC build fix: rename small variable and explicitly convert chart coordinates to long double. No intended functional changes.

# MCST-Watchdog 1.22.56 / Tracker Bridge V198 unchanged

Currency-aware realized and open totals. From 1.22.55 replace only the Watchdog EXE. See TESTI_1.22.56.txt. Earlier notes follow.

# MCST-Watchdog 1.22.55 / Tracker Bridge V198 – see TESTI_1.22.55.txt

Rebuild and replace both binaries. Earlier notes below are historical.

# MCST-Watchdog 1.22.54 – Open Positions, V197 stop sample (see TESTI_1.22.54.txt)

# MCST-Watchdog 1.22.53 – QuoteManager research cache (see TESTI_1.22.53.txt)

# MCST-Watchdog 1.22.52

Adds robust missing-stop fallback for the corrected V5 live logs. A calculated native stop remains first. When native stop calculation is unavailable, the log can provide an explicitly labelled strategy level, with filename and timestamp. Native diagnostic information is retained. A log is never described as broker-confirmed protection.

V5 LIVE records without a Direction column can use an unambiguous GoLong/GoShort marker from LogTradeReason. A known decimal convention from a matching LIVE trade can disambiguate the native three-decimal entry text. A later stop with a new timestamp clears an earlier same-second price conflict; conflicts at the newest timestamp still block use.

The supplied anonymized regression fixtures reproduce the three corrected logs: IONQ 35.98 USD, MGNI 32.22 USD, SATL 2.79 USD. IONQ/MGNI match the native entry and quantity. SATL has log entry 2.250 vs broker average 2.244. Its price is displayed only as a candidate, marked with that mismatch and excluded from stop P/L. No entry price is rewritten or matching tolerance loosened. Multiple possible trades, closed trades and stale or partial logs retain their exclusion rules.

## Install and use

Build ReleaseDeveloper | x64 (or the normal Release x64 for report use). Existing Bridge V197 remains compatible; there is no Bridge ABI or PowerLanguage change. The research functions from 1.22.51 remain present. No strategy/trading changes are included.

Back up the active logs, then replace only the three corrected IONQ/MGNI/SATL CSV files using TradesAndStops_LIVE_Corrected.zip supplied separately. In Open Positions -> MLRS logs..., keep live-log reading enabled, the correct log folder, and the matching broker/profile. Refresh the report. Do not copy backup/original files into the monitored folder. Preserve account filters and existing settings.

A numeric stop P/L still requires verified instrument currency and point value, or fresh matching automatic metadata. If these are unavailable the stop price can be shown while Stop P/L stays unavailable. This version does not invent a multiplier or resolve QuoteManager's inaccessible UI provider.

## Validation

The actual matching/fallback policy is tested with anonymized corrected log fixtures, including latest levels, native priority, account isolation and the SATL candidate exclusion. Existing portable performance, UI-substitute, native research and source checks pass. Windows/MSVC compilation and live MultiCharts verification are still required; no EXE/DLL binaries are included.

---

# MCST-Watchdog 1.22.51 - native Orders and QuoteManager research

Instrument Scan now requests Bridge command 57 (CaptureInstrumentResearch) from the exact selected MC process. Bridge internal build is V197; Protocol V2 framing is unchanged. Rebuild Watchdog and the Bridge DLL together. The existing PowerLanguage host exports are unchanged; no new indicator or input is needed for this research.

## Run and files

Build ReleaseDeveloper | x64 in Visual Studio 2022. Deploy the rebuilt Bridge DLL using the established stopped-instance procedure; do not overwrite a DLL loaded by a running live-trading instance. Verify Watchdog reports Bridge V197. Preserve existing configuration and strategy settings.

Open Order and Position Tracker at Orders. Also open QuoteManager at its symbol list (or an already-open instrument properties window). Do not edit properties or filters during capture. In Watchdog Developer Tools click Instrument Scan once. Leave the application open until the folder opens.

Each scan creates a timestamped folder under C:\MCExtras\InstrumentResearch. Send that whole folder as ZIP.

- SUMMARY.txt: coverage, Bridge command status, QuoteManager discovery and UI failures.
- NativeTrackerResearch.txt: native Bridge research, candidate page types/offsets and coordinate-labelled cell samples. A BLOCKED or PARTIAL result is evidence, not successful Orders extraction.
- QuoteManager_N.txt: exposed labels/cells from an already-open QuoteManager window. It does not open dialogs, invoke commands or edit settings. Editable and password values are omitted. Hidden fields and private databases are not read.
- Bridge.txt and the older Grid_N.txt/Orders.txt: available reference data and UI fallback results.

The native sampler runs on the Tracker UI thread, behind the existing exact current-profile, getter-code and window-link checks. It prioritizes Orders RTTI candidates, then other known page identities. Candidate page/grid offsets are evidence only and are never saved as approved production profiles. Unknown functions are never invoked.

Bounds: tab-pointer region 0x20..0x200, page-pointer region 0x20..0x300, at most eight grid samples, 24 row slots and columns 0..31 per grid, 2048 characters per cell with guard checks, mirrored row-capacity agreement and a 1 MiB output budget. A two-second shared UI sampling budget/cancellation applies between calls. Provider/RTTI calls are not a hard real-time guarantee. These samples do not establish all available columns or actual header semantics. Unsupported coordinates or a getter error stop sampling; partial evidence remains marked.

QuoteManager uses exposed Windows UI Automation only, with an executable-name check (QuoteManager.exe/QuoteManager64.exe), at most eight windows, 2000 nodes, and a soft 15-second shared budget. Grid samples retain the previous 100-row/128-column limits. This is a separate capability test because the verified Tracker getter cannot be assumed valid for QuoteManager. Instrument category, exchange, currency, point value and tick-size labels are sought; availability is not promised. No UI evidence is fed into production valuations.

Qty Left is now accepted as an alias of Quantity Left by the existing Orders UI reader. The alias alone does not solve a missing UI GridPattern.

Portable tests compile/exercise the actual new native sampler with substituted host primitives and the actual QuoteManager inventory with substituted Windows/UIA providers, alongside existing regression suites. Windows/MSVC compilation, PowerLanguage/MultiCharts runtime and actual QuoteManager capture remain required; no rebuilt binaries are supplied. No strategy code, orders or instrument settings are changed by this package.

---

# 1.22.50

Build MCST.sln with Visual Studio 2022, ReleaseDeveloper x64. Keep the existing compatible Bridge reporting a verified Tracker. Display Orders in Tracker and click Instrument Scan in Watchdog Developer. Leave Watchdog open. No manual PID or PowerShell required.

Each click creates a separate dated folder in C:\MCExtras\InstrumentResearch. Explorer opens it after the scan. SUMMARY.txt reports coverage and errors. Bridge.txt contains the available Bridge payload. Grid_N.txt records UI provider results, including unavailable patterns. Orders.txt requires a successful separate Orders read. Review financial data before sharing.

Native MDI discovery requires a unique matching frame in the Bridge process. No tab switching. Grid samples are unverified, limited to 100 rows by 128 columns, 4096 characters per cell and a soft 30 second shared grid budget. Provider calls can exceed this budget. Missing data does not establish absence of orders. No changes to trading, Bridge ABI or valuation.

# 1.22.49

- Add Developer Instrument Scan: schema-independent exposed Tracker fields, per-tab raw JSON, Bridge reference, coverage/error reporting and isolated provider timeout.
- Include the scanner in portable packaging. Existing instrument calculations and Bridge ABI are unchanged.

# 1.22.48 - Automatic Bridge metadata and queued currency conversion

- Bridge V196 adds current-chart symbol, exchange, category, price currency and BigPointValue publication.
- Watchdog requests USD/EUR rates asynchronously; PL performs the conversion on its chart callback.
- Native/log stop estimates can use returned MC conversion factors. Quote timestamps remain unavailable.
- Bare $ defaults to USD, as requested; explicit currency codes take precedence. No manual USD entry required.
- Expire metadata/rates, preserve sender age, reject conflicts, and restore an initially unknown selection when a single currency becomes available.
- Coverage remains limited to the host chart's instrument; this is not all-instrument discovery. Windows and PL runtime validation pending.

# 1.22.47 - Opt-in currency conversion diagnostic

Same host indicator, 100 USD to EUR, per-process diagnostic report. Source candidate only; Windows and PowerLanguage verification pending.

# MCST-Watchdog 1.22.46

Both report tabs now start at scroll position zero whenever reopened. Regular refreshes and relayouts of an already visible tab preserve the current reading position. Deferred Show all rows fitting resizes without jumping to the table.

Report layouts move children without intermediate repainting, then invalidate the entire panel and all children together. Sibling clipping prevents chart/control paints from extending into other controls. This addresses the stale chart labels and duplicated checkbox fragments observed over the Closed Trades table.

Unresolved Open Positions currency now points explicitly to P/L currency. For the verified USD account, click P/L currency..., enter USD, Save, and select the USD series if needed. No currency is guessed and old EUR history remains separate. Stop calculations still require matching stops and verified instrument terms.

Includes prior gray filter-label, printing, collapsible-header and USD reporting fixes. No strategy or Bridge changes. Portable tests cover report reopening, deferred fitting, scroll preservation and full-child redraw requests. Native Windows/MSVC compilation and live visual confirmation remain required.

---

# MCST-Watchdog 1.22.45

Fixes the Open Positions USD-symbol regression with a verified per-broker/account reporting currency. Click P/L currency..., enter USD only when MultiCharts reports that account in USD, and save. This setting persists. Dollar signs are resolved only for that account; explicit EUR/other codes remain unchanged. No FX conversion, rewritten history or guessed instrument terms.

Includes 1.22.44 Closed Trades gray filter-label backgrounds and 1.22.43 collapsible system status. Stop P/L still requires verified instrument currency/point value and a matching current stop. Missing or conflicting stops remain unavailable. For USD stocks, verify USD and point value 1 through Instrument details.

Previously captured EUR history remains EUR. Historical ambiguous dollar rows are not retroactively assigned USD. New collections use the verified currency. The Open Positions realized cards can remain partial/unavailable when stored history lacks usable values.

Source only. Native Windows/MSVC compilation and live visual acceptance remain required. Preserve INI, TradingData and Bridge V195. Build using the existing release workflow; test both tabs and their printing after setting the reporting currency.

---

# MCST-Watchdog 1.22.44

Closed Trades filter labels and the status note now use the same RGB(225, 229, 235) background as their summary area. Read-only diagnostics and lower white controls retain their existing backgrounds. No calculation or strategy changes.

Source-only release. Native Windows/MSVC build and visual acceptance remain required.

---

# MCST-Watchdog 1.22.43

Adds an up/down caret button directly before SYSTEM STATUS. Collapse hides update/status rows, keeps overall health visible and gives reports 350 additional pixels. Monitoring continues. The choice lasts for the current session.

Retains 1.22.42 UTF-8 conversion build fixes, printing and MLRS stop-log support. No strategy, currency-calculation or Bridge V195/Protocol V2 changes. Existing EUR history is not relabeled as USD.

Source only. Native Windows/MSVC compilation and live visual acceptance remain required. Preserve your INI, TradingData and compatibility configuration. Build using the existing Windows release workflow. Verify collapse/expand, each report tab, scrolling and printing after building.

---

# MCST-Watchdog 1.22.41

Adds separate Print / PDF controls for Closed Trades and Open Positions. Generates frozen standalone HTML/SVG reports with scoped charts and all selected table rows, opens the default browser for printing/PDF output, and preserves live view state. Includes source/missing-data qualifications and print pagination styles. No strategy or Bridge change; see UPDATE_1.22.41.md.

---

# MCST-Watchdog 1.22.40

Clarifies current-card and selected chart/table periods. Adds optional MLRS V4/V5 live stop-log fallback, exact user-confirmed V5-origin exceptions, header-driven parsing and an independent Stop price column. Keeps native Orders priority and currency-safe scenario totals. Fixes false performance preference-save warnings caused by treating an INI cache flush's zero return as failure. No strategy changes; see UPDATE_1.22.40.md.

---

# MCST-Watchdog 1.22.39

Renames the historical report to Closed Trades and adds general Open Positions. Both share shaded summaries and etched dividers. Adds current/conditional stop P/L, paired bars and position details, exact account/currency scope, verified per-instrument point values, independent read-only Orders UIA enrichment and persistent minute snapshot curves. Extends window restoration across both report tabs. No strategy dependency or Bridge/protocol change. Orders accessibility on the actual MC installation still requires verification; see UPDATE_1.22.39.md.

---

# MCST-Watchdog 1.22.38

Adds a full-width gray etched divider attached to the tab bottoms and whitespace above the tabs. Shares tab/content geometry between painting and the embedded report panel. Shows signed monthly P/L labels in green/red, preserving neutral zero, gray unavailable and partial markers. See UPDATE_1.22.38.md.

---

# MCST-Watchdog 1.22.37

Captures main-window placement before report enlargement and restores it when returning to ordinary tabs. Preserves normal/maximized state, avoids overwriting the baseline during report auto-fit, hides the panel before restore, and uses the ordinary placement for shutdown persistence. See UPDATE_1.22.37.md.

---

# MCST-Watchdog 1.22.36

Renamed report navigation to Show diagnostic report / Return to trade table; added a dedicated return button above the report. Return preserves the selected month, rows and sorting. Set the read-only report background to opaque matching system colors, request background erasure on view switches, and use a report-specific fixed-width font. Native Windows scroll rendering still requires confirmation. See UPDATE_1.22.36.md.

---

# MCST-Watchdog 1.22.35

Added Show all rows above the month-event table. Measures native row/header heights, expands the table and grows the main window within monitor bounds; small screens retain scrolling. Persists both states across restarts, including when a date edit is unfinished. Source only; see UPDATE_1.22.35.md.

---

# MCST-Watchdog 1.22.34

Restored Side using consistent chronological Position History state and signed quantities. Fixed Flat closure Quantity/Entry value by using the stored pre-close state, including pre-range context. Ambiguous same-timestamp transitions and missing data remain unavailable. Result totals and contributing-event filters are unchanged. See UPDATE_1.22.34.md.

---

# MCST-Watchdog 1.22.33

Added Entry value immediately before Result in monthly contributing-event rows and month text exports. Uses absolute stock quantity × stored average entry price, rounded once at display precision. Preserves native currency/units and displays unavailable for unsafe inputs. Removed the misleading Side column from month details/exports; a stored Flat status is not converted into a guessed Long/Short direction. Other calculations and UI behavior are unchanged. Source-only candidate; see UPDATE_1.22.33.md.

---

# MCST-Watchdog 1.22.32

Embedded Trading Performance tab with a centered year, calendar-year navigation, a concise table of result-contributing events, and persistent last selections. Source-only test candidate; no Windows binary or native Windows visual verification is included. See [update and test instructions](UPDATE_1.22.32.md). An offline interactive companion is in Preview/MCST_Watchdog_1.22.32_Preview.html.

---

# MCST-Watchdog 1.22.31 — monthly account chart and event drill-down

Add a native Win32/GDI monthly reported P/L bar chart inside Trading Performance. Choose a broker/profile-account-currency series; account numbers reused across brokers and different currencies remain separate. Positive bars are green, losses red, actual calculated zero blue; unavailable data grey, excluded amounts marked *, overflow withheld. Missing months are represented explicitly and never inferred as zero. Exact integer hundredths use the existing money policy.

Click a month column to display its cached account events below, including timestamp, symbol, side, quantity, price, original P/L and INCLUDED/EXCLUDED treatment. Other currencies are shown for context but excluded from the selected bar; included rows reconcile exactly to the bar. Full report restores the existing report and account snapshots. Save current view... exports the displayed drill rather than refreshing away from it. Dirty filters are flagged; clicks remain bound to the chart's immutable query snapshot until Refresh / Calculate.

Twelve-month paging defaults to the most recent page. A common Y-axis across the selected series/range supports comparison between pages. Chart ranges are bounded to 240 months with an explicit message; longer text reports remain available. Resizing recomputes geometry and hit testing. Adaptive initial window sizing uses the desktop work area. SQL History queries bind date/account/profile filters instead of loading all stored history.

No Bridge change: retain V195 and the existing four-page profile. Update the Watchdog EXE in the same deployment directory and preserve INI/TradingData. No new MC learning required. Open Trading Performance, select dates/filters, Refresh / Calculate, choose Chart series, then click a column. The chart is stored reported P/L, not verified net profit or a reconstructed account balance; MC history coverage, costs and event semantics remain provisional.

Validated: 307 source/package checks; pure chart/model/geometry/hit/drill tests; actual monthly/report/paint/click/selector/paging/export event code through Windows/GDI/SQLite dispatch mocks; real SQLite parameterized filter/injection tests; existing Tracker UI component harness. Chart model and extended monthly harness passed ASan/UBSan with leak detection disabled. No native Windows/MSVC build or real GDI rendering check. Source package only.

## Earlier release notes (historical)

# MCST-Watchdog 1.22.30 / Bridge V195 — Position History and monthly performance

Append Position History as guided page 3 (existing page indices preserved). Require all four complete tables/manual confirmations and four repeat reads before enabling a separate Profile.Guided-Tracker-History-6B0349D7-3354624 section, minimum bridge build 195. Preserve the old enabled three-page profile and prefer the valid four-page section. The 0x78 History page candidate is supported by the existing layout and supplied current-build pointer capture; exact grid/getter/code checks precede any call, and the user must compare actual output with MC.

Approved normal History uses the complete row-aligned UI chunk scanner, including late rows after empty gaps. Up to 100000 slots, 120 seconds per page, 2 MiB escaped snapshot History budget; incomplete/oversize reads are withheld. Legacy bounded readers retain their existing limits. Guided reads retain 3 MiB/page; the four-page commit client wait is 560 seconds.

Trading Performance now displays currency/account/profile-separated monthly reported P/L, first/latest saved account balances/equity with capture timestamps, filters, explicit no-data/partial-data states and UTF-8 report export. Exact integer hundredths replace floating-point aggregation in this window. Unknown currencies/ambiguous formats are excluded visibly; no FX or net-profit claim. Existing SQLite monthly/history tables and records remain intact; monthly_latest is added alongside, seeded from existing first snapshots. Latest snapshots update only when values or the local day changes. Raw History deduplication retains occurrence counts; later revised trade rows cannot be reliably reconciled without stable trade IDs, so results remain provisional.

Build Release x64, stop MC before replacing EXE/DLL, restart and verify V195. Re-run Test Tracker for Accounts, Open Positions, Recent Logs AND Position History; compare/confirm all four and save. Then allow normal collection and open Trading Performance, choose dates/account/profile and Refresh / Calculate. Do not delete INIs or TradingData. Historical balance snapshots cannot be reconstructed retrospectively. Check MC's own History range; complete monthly trade coverage is not certified. See PAIVITYS_1.22.30_FI.md for detailed instructions and limits.

Validated: source/package checks; four-page guided and actual UI implementation harnesses with Windows/MC substitutes; normal full History late-row retention; old profile preservation; actual monthly collector/report harness with SQLite dispatch substitutes; money/date tests; real SQLite execution of production migration/update/dedup/rollback SQL. Component ASan/UBSan checks passed with leak detection disabled. No native Windows/MSVC build or actual MC History validation was run. Source package only.

## Earlier release notes (historical)

# MCST-Watchdog 1.22.29 / Bridge V194 — confirmation and results export

Fix the guided Tracker UI workflow after the successful 1.22.28 native read test. Retain per-page observed row counts and comparison checkboxes across page changes and rejected confirmations. Display the full read's non-empty row count. Supply the exact reference cell from that same complete result through a read-only field, avoiding retyping/encoding/control-character mistakes; explicit manual comparison and the observed row count are still required.

Show named page stages, detailed Confirm rejection reasons, and an actionable list of Save blockers beside Recheck and save profile. Empty Positions is supported with observed count 0; all-empty sessions remain blocked. Restarting an active test asks before discarding progress. The existing cell/row/full-table/manual-confirm/repeated-read/profile-enable safeguards are retained. Profile minimum bridge build remains 191.

Copy results retries a busy clipboard asynchronously and reports success or failure. Save results... provides a user-selected UTF-8 text file with confirmation states, counts, cached page results and bounded history; creation, short write and flush failures are reported. No automatic research dumps. Export remains available after successful profile save. Confirm/Save occupy one button row, export/Close a second row, with separate status/error text.

Build Release x64 with Visual Studio 2022; replace EXE and loaded Bridge DLL with MC stopped, then restart and verify V194. Follow PAIVITYS_1.22.29_FI.md. Normal monitor, AutoTrading, process classification, native offsets and 1.22.28 chunked capacity-aware scans are unchanged. Comdlg32.lib is linked explicitly for the new save dialog.

Validation: source/package checks, portable policy tests, actual UI implementation component harness with Win32/transport/clipboard/file-dialog substitutes, and the Bridge session harness. Tests cover correcting a rejected confirmation; per-page draft retention; exact reference request; two non-empty pages plus empty Positions through enablement/commit; all-empty rejection; clipboard busy/allocation/set failures; file create/short-write/cancel; export after save. Both component harnesses passed ASan/UBSan with leak detection disabled. No native Windows/MSVC or Windows UI test was run; source only.

Test-only MCST.Tests/Win32ValidationMocks must never be added to a Windows product include path. Standalone Linux harness commands are documented in Docs/TESTING_1.22.29.md.

## Earlier release notes (historical)

# MCST-Watchdog 1.22.28 / Bridge V193 — capacity-aware guided validation

Fix the reported 10000-slot Accounts preflight rejection. Accept up to 100000 capacity slots, matching the existing normal reader bound. Do not equate capacity with non-empty data rows. Preflight reports all page capacities before any private getter calls.

Full guided reads visit every slot, including rows after empty gaps, in row-aligned UI callbacks of at most 128 slots, yielding after roughly 50 ms once a row completes. A checked 2-second chunk budget and 120-second page budget bound the scan; a running private call cannot be forcibly preempted. Each chunk rechecks identity and capacity; results are combined only after complete coverage. Escaped text plus row framing is bounded to 3 MiB in aggregate, below the unchanged 4 MiB protocol payload limit. Client waits allow 150 seconds per request and 420 seconds for three commit rechecks; elapsed time and cancellation remain available. Output/audit capacity increased.

Cell, row, full table, manual UI comparison and repeated complete reads still precede profile enablement. No guessed offsets or ABI changes. Existing profiles retain minimum_bridge_build=191. Normal monitoring scan policy, AutoTrading, process classification and Learn MC button conditions are unchanged.

Build Release x64 in Visual Studio 2022. Stop MC before replacing the loaded DLL; update both EXE and Bridge, restart, verify V193, then use Test Tracker. Compare returned non-empty rows, not allocated capacity. Copy results copies to the clipboard. See PAIVITYS_1.22.28_FI.md for Finnish instructions.

Validated with mocked Win32/MC: the entire three-page 10000-slot workflow through profile save; sparse late data; yielding; aggregate payload rejection; total deadline; disconnect; previous rejection and persistence tests. No native Windows/MSVC/MC validation or prebuilt binaries. This removes the observed capacity blocker; it does not assert that private ABI calls work on the actual host.

## Earlier release notes (historical)

# 1.22.27 — Tracker anchor diagnostics

Diagnostic-only update to 1.22.26, Bridge V192. No ABI offsets, row limits, accepted fingerprints, getter identity, or profile authorization rules changed. Existing guided profiles retain minimum_bridge_build=191.

Guided preflight now reports the first failed anchor independently: page/grid pointer read or null, grid vtable mismatch, getter pointer mismatch, mirrored row reads/mismatch, actual capacity overflow, or getter code identity. Evidence includes PID, page index, addresses, expected pointers, and decimal/hex row values. Rejected anchors never invoke the private getter or write profiles.

Build Release x64 with Visual Studio 2022. Replace both EXE and Bridge DLL with MC stopped, restart MC, verify V192, then run Test Tracker preflight and paste Copy results. Clipboard output is not a saved research file. This release diagnoses the reported Accounts rejection; it does not claim native compatibility is fixed.

# 1.22.26 — 2026-11-29

Adds the real guided Tracker validation pipeline and Bridge V191: selected-PID
preflight, UI-thread cell/row/full reads, manual UI comparisons, repeated checks,
profile commit, cancellation and memory-only results. Current test host supported;
no separate VM requirement. AutoTrading behavior retained.

# 1.22.9 — 2026-11-28

- Added bounded passive background AutoTrading discovery to the normal compatibility-learning flow.
- Automatically samples controlled ON/OFF transitions; idle samples are ignored and analysis runs once per new evidence set.
- Retains strict unique-candidate acceptance; ambiguous or inconclusive results never replace the active profile.
- No AutoTrading toggles, UI input, order actions, or process-memory writes are performed by Watchdog.

# 1.22.8 — 2026-11-28

- Added verified AutoTrading candidate object identity, PID/window and state-history diagnostics.
- Clarified separate single-chart research sessions.
- No production reader/profile behavior changes.
# 1.22.8 — 2026-11-28

Keeps ambiguous controlled AutoTrading learning sessions alive and guides the user
through additional ON/OFF transitions (up to the existing nine-snapshot limit).
The research report now lists every strictly verified candidate field and the
finish dialog reports snapshot, transition and candidate counts. A profile is
still saved only when exactly one candidate passes the existing strict checks.
Tracker Snapshot status details now include per-section success, row counts,
call success/attempt counts, section diagnostics and page/SEH counters. This is
diagnostic visibility only; it does not weaken compatibility checks or guess a
Tracker profile. Windows/MSVC and live MC17 acceptance remain required.

# 1.22.6 — 2026-11-13

Makes no-main-window MC processes informational rather than warnings. Shows the
learning button only for confirmed Update required compatibility, preventing
startup UNKNOWN from briefly exposing it. Retains all process monitoring.

# 1.22.5 — 2026-11-13

Separates MC main-window instances from other detected executable processes.
Lists classified PIDs and distinguishes untested no-window processes from actual
unresponsive main windows. Keeps all-process monitoring and AutoTrading logic.

# 1.22.4 — 2026-11-13

Repairs three malformed ProjectReference GUID metadata elements causing MSB3107
in 1.22.3. Header registration remains a root-level project item. Adds structure,
GUID syntax and target GUID regression checks. No runtime logic changes.

# 1.22.3 — 2026-11-13

Raises learning object-data budget 8 -> 256 MiB per snapshot and retained
candidate cap 4096 -> 65536. Adds limit-specific counters to failure diagnostics.
Retains scan/profile verification and all 1.22.2 UI features.

# 1.22.2 — 2026-11-13

Adds the normal-build Learn MC version… button for Update required or an
UNKNOWN enabled AutoTrading monitor. Reuses the existing guided learning
workflow, with a re-entry guard. No reader or trading behavior changes.

# Changelog

## 1.22.1

- Moved PrepareDynamicTrackerProfile from the currency research routine to the
  normal Tracker snapshot reader, after its definition and before object discovery.
- Corrected the version diagnostic member to atonpTrackerImageSize.
- Removed MSVC constant-condition UI warnings and the OBJID_CLIENT signed-conversion warning.
- Advanced Tracker Bridge to V183; Protocol V2 unchanged.


## 1.22.0

- Added controlled dynamic AutoTrading learning and exact-build profile caching
  to the normal user build; reject ambiguous fields and changed process/module identities.
- Added bounded RTTI Tracker page/grid discovery with exact trusted getter-code
  evidence and two complete matching snapshots before persistent promotion.
- Kept unchanged-ABI restrictions explicit; unknown getter code is never invoked
  by the new discovery path. Bridge build V182, Protocol V2.
- Replaced recurring disk traces with bounded memory histories and limited fatal
  startup logging to one 256 KiB file.
- Removed redundant INI writes, fixed competing compatibility metadata writers,
  bounded alert suppression memory, and cleaned temporary email files on failures.
- Made scheduled local report copies opt-in; explicit exports remain available.
- Added portable discovery/retention regression tests and source validation.

## 1.21.8

- Replaced the five-pixel painted Activity/Email scroll marker with a native
  18-pixel Windows vertical scrollbar.
- Added thumb dragging, line arrows, page-area navigation and continuous thumb
  tracking for both normal history tabs.
- Expanded mouse-wheel scrolling to work over the tab headers and content.
- Hides the scrollbar automatically when all session entries fit and on the
  Developer Tools tab.
- Retained the 1.21.7 compatibility-strip and main-header layout unchanged.

## 1.21.7

- Moved MultiCharts compatibility information into a dedicated narrow strip
  above the logo and application name.
- Added a full-width horizontal separator below the compatibility strip.
- Kept the logo, product title and larger overall-health status together in
  the main header below the separator.
- Preserved one horizontal center for the small compatibility indicator and
  larger overall-health indicator.
- Shifted the remaining dashboard content and fixed status-row menu controls
  down by 28 pixels so drawing and interaction remain aligned.
- Retained the taller history panel, bounded session histories, build-gated
  Developer Tools tab and MC16/MC17 compatibility behavior from 1.21.6.

## 1.21.6

- Shifted both upper-right status indicators left while retaining their shared
  center, giving the compatibility text substantially more horizontal space.
- Restored the subtle separator below the narrow compatibility row without
  drawing it through the logo or application title.
- Stopped the rounded history tabs exactly at the horizontal panel separator.
- Aligned the differently sized compatibility and overall-health indicators
  to the same horizontal center in the upper-right header.
- Increased the normal dashboard height from 810 to 960 pixels and the minimum
  window height from 720 to 880 pixels, giving the history tabs substantially
  more room for visible events.
- Corrected the MSVC `std::max` type mismatch in the history-row calculation
  by converting Win32 `RECT` coordinates explicitly to `int`.
- Added `Latest Activity` and `Latest Emails` tabs with a visible scroll
  position and mouse-wheel navigation.
- Both histories retain up to 1,000 entries from the current Watchdog session.
  Email history records completed sends and failures without reading an inbox.
- Added a third `Developer Tools` tab only to the Developer build and removed
  research controls from the ordinary monitoring view.
- Restyled ordinary `? Help` with the same blue circled-question-mark treatment
  as Developer Help.
- Retained the rounded click-to-read detail bubble for long history rows.

## 1.21.1

- Added a lightweight rounded detail bubble for truncated `SYSTEM STATUS`
  descriptions.
- Added the same click-to-read behavior to truncated `LATEST ACTIVITY` detail
  rows, including the event timestamp in the expanded view.
- The bubble wraps the complete text, supports selection and copying, stays
  inside the active monitor and closes when focus moves elsewhere or Esc is
  pressed.
- The mouse pointer changes to a hand only over text that is actually
  truncated and can be expanded.

## 1.21.0

- Added a continuously visible `MC Compatibility` status and a compact
  compatibility banner in the upper-right header area.
- Added conservative AutoTrading adaptation for nearby MC16/MC17
  `Charting.dll` builds. A family template is accepted only after at least two
  strategy objects are found and every state byte is a valid boolean with no
  read failures.
- Cache successful automatic profiles by the exact new DLL fingerprint in
  `MCST-Compatibility.ini`; every later read still revalidates live objects.
- Added clear `Verified`, `Auto-adapted`, `Checking...`, and `Update required`
  compatibility states. An unvalidated layout remains unavailable.
- Split ordinary and maintenance interfaces at build time. `Release|x64`
  contains no accessible research controls, while `ReleaseDeveloper|x64`
  builds `MCST-Watchdog-Developer.exe` with the retained Developer Mode tools.
- Replaced ordinary Help with user-facing startup, compatibility, updating,
  warning, safety and privacy guidance.
- Retained the verified MC16/MC17 profiles, Tracker Bridge V181, Protocol V2
  and the 1.20.17 bounded queue-warning expiry.

## 1.20.17

- Prevented a previously confirmed red MultiCharts queue warning from remaining
  active indefinitely when later visual checks cannot inspect the field.
- Retained a two-refresh grace period for temporarily covered windows and
  expire the stale warning on the third consecutive unchecked refresh.
- Reset the expiry counter whenever a checked red or clear result is obtained,
  so current visual evidence always takes precedence.
- Restored the `SYSTEM HEALTHY` headline when every monitored status is green;
  an incomplete visual check is now an overall qualifier only while an actual
  queue warning is still retained.
- Retained the verified MC16 and MC17 AutoTrading and Tracker profiles, Tracker
  Bridge V181, Protocol V2, the embedded header logo and all passive research
  tools unchanged.

## 1.20.16

- Added an exact fingerprint-scoped MC17 Tracker profile for
  `ATOnPTracker.dll` timestamp `0x6AB58F4C`, image size `3534848`, and
  CATPTTabView primary vtable RVA `0x1D78D8`.
- Retained the verified MC16 Tracker profile and all existing MC16 behavior
  unchanged.
- Confirmed from the passive MC17 capture that the Accounts and Open Positions
  extractor RVAs remain `0x10FAE6` and `0x10FF56`.
- Later unknown MC17 subversions use bounded RTTI discovery and structural
  validation without inheriting either version's fixed vtable address.
- Raised Tracker Bridge to internal V181 while retaining Protocol V2.

## 1.20.15

- Extended the existing Developer Mode `Tracker Capture` action with a
  fingerprint-independent, passive MC17 locator report.
- The new report records the ATOnPTracker fingerprint, RTTI resolution,
  bounded process-wide object candidates and all discovered RTTI type names.
- Made a research capture useful even when legacy table extraction fails, so
  an updated production profile can be developed from a changed MC build.
- Raised Tracker Bridge to internal V180 while retaining Protocol V2 and all
  verified MC16 production behavior.
- Highlighted the rightmost Developer Help button with a blue owner-drawn
  style and a universally recognizable circled question mark.

## 1.20.14

- Added the doctor-and-patient artwork as an embedded transparent header logo
  immediately before the MCST-Watchdog name.
- Kept the compact native Windows title bar and its descriptive version text:
  `MCST-Watchdog 1.20.14 - MC16 + MC17 AutoTrading`.
- Preserved the existing dashboard section positions, health headline and
  production controls; the logo does not require a separate installed file.
- Preserved the verified MC16 and MC17 AutoTrading profiles, Tracker Bridge
  V179, Protocol V2 and all monitoring behavior from 1.20.13.

## 1.20.13

- Added `Publish-GitHub-Release.ps1`, a single-command Windows PowerShell 5.1
  release helper that validates, commits, pushes, tags, and starts the GitHub
  Release workflow using the configured GitHub Desktop `git.exe` path.
- Made the helper normalize only the MIT `LICENSE` file to UTF-8 with BOM
  before validation, using strict UTF-8 with a Windows ANSI fallback and a
  code-point-built copyright holder name. This avoids dependence on the local
  Windows code page without rewriting other project files.
- Disabled the Git pager for staged-diff checks so the GitHub Desktop bundled
  `git.exe` does not depend on a separately discoverable `less.exe`.
- Corrected the release-notes heading to the exact publication contract and
  made that heading failure report separately from the retained-content checks.
- Added an exact-fingerprint MC17 AutoTrading production profile for
  `Charting.dll` timestamp `0x6AB57EE6`, image size `18624512`, strategy vtable
  RVA `0xB74CF0`, and AutoTrading offset `0x18`.
- Based the profile on the unique full `4/4` controlled match with two
  transitions in each direction and no unchanged or ambiguous transitions.
- Preserved the verified MC16 profile (`0x6A5684BF / 18493440`, RVA
  `0xA457B8`, offset `0x142`) unchanged.
- Replaced title-substring process discovery with exact executable identity
  for `MultiCharts64.exe` and `MultiCharts.exe`, explicitly excluding Watchdog.
- Made release validation read publication files explicitly as UTF-8, avoiding
  false failures for the copyright holder's non-ASCII name in Windows
  PowerShell 5.1.
- Limited the active-INI publication check to source/package content; ignored
  `bin`, `obj`, `dist`, and `.git` working directories no longer cause false
  failures while active source-tree INI files are still rejected.
- Retained unknown-build rejection, passive research, Tracker Bridge V179,
  Protocol V2, and all 1.20.12 behavior.

## 1.20.12

- Replaced the fixed MC16 AutoTrading research candidate list with a dynamic,
  read-only scan of the active `Charting.dll` layout.
- Made each controlled snapshot compare stable candidate objects across all
  detected MultiCharts processes and rank exact `0 -> 1` / `1 -> 0` changes.
- Added the `Charting.dll` PE timestamp and image size to every research
  snapshot so a verified result can be tied to the exact MC17 build.
- Prevented an empty research session from recommending the first legacy
  candidate; it now reports `NO CANDIDATE FOUND`.
- Preserved the verified MC16 production compatibility profile unchanged.
- Retained the 1.20.11 iOS Mail correction and Tracker Bridge V179 unchanged.

## 1.20.11

- Added real non-breaking separators between HTML status, value and detail
  cells to stop iOS Mail from creating false combined email addresses.
- Preserved fixed-width status alignment and the legitimate address link.
- Retained the 1.20.10 headline correction and Bridge V179 unchanged.

## 1.20.10

- Restored `SYSTEM HEALTHY` as the Dashboard headline for every Healthy
  overall state.
- Added distinct `INITIALIZING` and post-startup `CHECK INCOMPLETE` headlines
  for genuinely unfinished or Unknown monitoring states.
- Retained covered queue-warning monitoring and Bridge V179 unchanged.

## 1.20.9

- Adds a bounded covered-statusbar rendering trial in a disposable helper
  process (300 ms wait, at most two attempts/refresh, rotating PID budget,
  60-second per-statusbar cooldown).
- Requires two completed red renderings for an experimental positive.
  Failed/non-red renderings remain unknown and cannot clear a warning.
- Preserves visible screen checks and clean email summaries. Windows live
  rendering remains unverified; see COVERED_QUEUE_PROBE_TRIAL.txt.

### Retained Tracker recovery implementation (not new in 1.20.9)

- Bumped the Tracker Bridge internal build from V178 to V179 while retaining
  Bridge Protocol V2.
- Added direct, fully revalidated reuse of the most recently accepted
  CATPTTabView address as the first recovery stage.
- Prioritized remembered allocator neighborhoods and changed the targeted
  locator to scan 256 KiB memory blocks instead of performing a protected read
  for every pointer-sized value.
- Added a bounded process-wide RTTI fallback immediately after a targeted miss.
- Applied the exact verified profile vtable and strong structural acceptance
  requirements to candidates returned by every recovery stage.
- Replaced the fast/expanded/wide targeted retry loop with 30-second initial,
  60-second intermediate, and five-minute persistent-failure cooldowns.
- Added recovery-stage diagnostics and regression coverage for the new budgets
  and backoff thresholds.
- Retained the Watchdog Dashboard, monitoring behavior, MIT package safeguards,
  Release x64 target, and Node.js 24-compatible GitHub Actions workflow.

## 1.20.1

- Updated `actions/checkout` from v4 to v5 for Node.js 24 compatibility.
- Updated `microsoft/setup-msbuild` from v2 to v3 for Node.js 24 compatibility.
- Corrected a stale Saxo sample regression assertion that still expected the
  deliberately removed `[10 rows]` Open P/L summary comment. The test now
  requires the label and amount in their intended columns and an empty comment
  field, matching the production report contract.
- Updated release validation, version resources, package names, and publication
  instructions for the `v1.20.1` maintenance release.
- Retained all 1.20.0 monitoring behavior, Tracker Bridge V178, Protocol V2,
  and the MIT-licensed portable-package contract unchanged.

## 1.20.0

- Established the first public Semantic Versioning release, based on the
  validated internal 1.114-R46 build.
- Standardized public release tags as `vX.Y.Z`; the package builder continues
  to require an exact match between the tag and source version.
- Updated Windows version resources, package names, documentation, validation,
  and release automation for version 1.20.0 without changing monitoring logic.
- Fixed activity-history duplication caused by appending `previousActivity`
  after the same history had already been carried through `CollectStatus`.
- Added a tested merge that removes exact duplicates by timestamp, state, and
  text, retains genuine events created during an in-flight refresh, restores
  newest-first order, and limits the history to ten entries.
- Aligned the Latest Activity timestamp column with the System Status state
  column through the shared `DashboardRowLayout.stateLeft` coordinate.
- Retained the R45 shared detail-column alignment and all R44 panel spacing.

## 1.114-R45

- Aligned the Latest Activity detail column to the exact same
  `DashboardRowLayout.descriptionLeft` coordinate used by System Status.
- Applied the shared alignment to both the standard Accounts/Uptime details and
  the repeated long descriptions in retained activity-history rows.
- Shortened the timestamp cell to end ten pixels before the shared detail
  column, preserving a clear visual gap without overlap.
- Retained all R44 layout, monitoring, and activity-history behavior.

## 1.114-R44

- Raised the complete Developer tools panel by ten pixels, increasing its
  visible separation from the production-button row from 8 to 18 pixels.
- Added an activity-detail fallback: when an activity has no separate detail
  field, its full description is also drawn in the wide right-hand detail
  column while the compact left description remains available for scanning.
- Retained the description, timestamp, and detail column alignment, uniform
  20-pixel row height, text-only presentation, and bounded ten-event history.
- Retained all R43 monitoring behavior, Tracker Bridge V178, and Protocol V2.

## 1.114-R43

- Corrected the additional Latest Activity rows to use the exact same column
  order as the original summary rows: description at left and full local date
  and time in the adjacent value column.
- Removed the remaining time-first presentation introduced in R41/R42.
- Kept all activity rows text-only with the same font, colors, 20-pixel row
  height, and no status indicators or separators.
- Retained the bounded ten-event history and all R42 monitoring behavior.

## 1.114-R42

- Corrected the R41 activity-history presentation: the retained activity rows
  no longer use System Status indicators, separators, or status-row styling.
- Developer mode off now presents the existing bounded ten-event history as
  uniform Latest Activity text rows with time on the left and event text on the
  right.
- Reduced every Latest Activity row to the same compact 20-pixel height and
  shows as many complete rows as fit above the production buttons.
- Developer mode on retains the compact three-row layout and its dedicated
  Developer tools panel.
- No monitoring, alerting, or stored event-history behavior was changed.
- Retained all R41 and R40 monitoring behavior, Tracker Bridge V178, Protocol
  V2, and the MIT license.

## 1.114-R41

- Made Latest Activity adaptive to the available Dashboard space.
- When Developer mode is off, the panel now fills the space above the main
  production buttons with the newest retained activity events.
- When Developer mode is on, the existing compact three-row summary remains
  unchanged so the read-only Developer tools panel keeps its dedicated space.
- Reused the existing bounded ten-event history; no new polling, background
  work, or monitoring load was added.
- Retained all R40 Dashboard refinements, MultiCharts Health behavior, Tracker
  Bridge V178, Protocol V2, and the MIT license.

## 1.114-R40

- Tightened Dashboard System Status spacing and substantially reduced Latest
  Activity row spacing.
- Added a dedicated pale blue-grey `DEVELOPER TOOLS · READ-ONLY DIAGNOSTICS`
  panel so Developer controls cannot overlap operational text.
- Increased Developer button height and font slightly while retaining a clear
  distinction from normal production controls.
- Increased the minimum and default Dashboard height for a more comfortable
  layout and normalized previously undersized saved window heights.
- Replaced user-facing AutoTrading object terminology with chart/charts while
  preserving precise internal memory-object names in the source.
- Retained all R39 MultiCharts Health behavior, Tracker Bridge V178, Protocol
  V2, and the MIT license.

## 1.114-R39

- Added lightweight health monitoring for every running MultiCharts desktop
  process as the first Dashboard status row.
- Added bounded UI responsiveness, visible `q / s` queue, CPU, private memory,
  handle, GDI/USER-object, process-disappearance, and available-memory checks.
- Added a per-process MultiCharts table to status reports plus health transition
  alert and recovery emails using the existing email configuration.
- A changed MultiCharts process set now forces one immediate AutoTrading rescan,
  distinguishing a lost empty instance from a lost trading instance through the
  existing minimum-active requirement.
- Moved the compact Dashboard header upward to make room for the new row.
- Retained Tracker Bridge V178, Protocol V2, and all R38 monitoring/reporting
  behavior.

## 1.114-R38

- Removed bracketed row-count and currency-explanation comments from Open
  Positions P/L summary rows so they cannot widen the report columns.
- Retained the Total Open P/L amount and each visible account's current-month
  Realized P/L amount or concise availability state.
- Added regression checks for empty summary-comment cells.
- Retained all R37 behavior, Tracker Bridge V178, Protocol V2, and MIT license.

## 1.114-R37

- Added the canonical MIT License with
  `Copyright (c) 2026 Mika Tättäläinen`.
- Included `LICENSE` in the generated portable Windows package.
- Added release validation for the license text, copyright holder, and runtime
  package mapping.
- Updated GitHub publication, maintainer, installation, README, release-note,
  build, and validation documentation for licensed public distribution.
- Retained all R36 runtime behavior, Tracker Bridge V178, and Protocol V2.

## 1.114-R36

- Added `.gitignore` protection for active INI files, credentials, keys, build
  output, runtime reports, and research captures.
- Added `.gitattributes` with deterministic Windows/source/document line endings.
- Added inert Watchdog and Compatibility `.ini.example` templates to the
  source and generated portable user package.
- Added a first-publication checklist covering GitHub Desktop, Actions
  permissions, manual artifact validation, exact release tagging, package
  inspection, and the repository owner's licensing decision.
- Retained R35 GitHub build automation, Tracker Bridge V178, and Protocol V2.

## 1.114-R35

- Added a GitHub Actions Windows Release x64 build with source validation and
  mandatory `MCST-LogicTests.exe` execution.
- Added a tag-gated GitHub Release that publishes a portable runtime ZIP and
  SHA-256 checksum; manual workflow runs create artifacts without publishing.
- Added deterministic portable packaging that excludes user INI files,
  credentials, test binaries, symbols, libraries, objects, and source code.
- Added portable-install and GitHub release-maintainer documentation.
- Retained all R34 monitoring behavior, Tracker Bridge V178, and Protocol V2.

## 1.114-R34

- Added a prominent Developer-tool operating rule above the Help selector and
  repeated it inside Overview and every individual action topic.
- Clarified that the tools are normally used only after a MultiCharts update,
  a changed exact Charting.dll/ATOnPTracker.dll fingerprint, or an explicit
  developer request; they are not normal monitoring controls.
- Added the same rule to the README, User Guide, Developer Guide, Installation
  Guide, Release Notes, Build Information, and validation checklist.
- Added regression coverage that requires the rule in every Help topic.
- Retained Watchdog report behavior, Tracker Bridge V178, and Protocol V2.

## 1.114-R33

- Replaced the single long Developer Help document with a two-pane topic
  selector covering every Developer toolbar action independently.
- Added beginner-oriented Goal, Purpose, When to use, Preparation, Action,
  Success, Next step, Failure, and Safe operation guidance for each tool.
- Clarified that an AutoTrading capture changes only the AutoTrading ON/OFF
  state of one strategy on one chart; no other chart or strategy setting is
  changed between snapshots.
- Added regression coverage for the complete help-topic set and the exact
  controlled AT Capture instruction.
- Added a persistent, default-off Developer mode checkbox to the right of
  Reload Settings and reduced the research toolbar height to 20 pixels.
- Retained Tracker Bridge V178 and Protocol V2 unchanged.

## 1.114-R32

- Renamed the Release regression executable to `MCST-LogicTests.exe` and the
  solution project display name to `MCST.LogicTests`.
- Added explicit pass/fail exit codes and failure diagnostics to LogicTests.
- Moved the actual fast/expanded/wide Tracker recovery-tier decision into the
  shared `TrackerRecoveryPolicy.h` and added threshold, budget, cooldown, and
  fallback regression tests.
- Bumped Tracker Bridge to V178; Protocol V2 and the read-only recovery budgets
  remain unchanged.
- Enlarged normal Status Report dots to `1.5em` while retaining the Overall dot
  at `2em` and preserving the fixed-width status column.
- Added a Developer toolbar Help button and a resizable, scrollable guide for
  every Developer action, including the ordered AutoTrading research workflow.
- Expanded the User and Developer guides with button-by-button purpose, usage,
  output, and safety information.

## 1.114-R31

- Added fast, expanded, and wide fingerprint-scoped CATPTTabView recovery tiers.
- Prevented repeated 20-40 second process-wide scans after a persistent failure.
- Retained validated allocation-neighborhood hints for recreated Tracker objects.
- Added recovery tier, candidate, score, rejection, byte/time-limit, elapsed-time,
  and final-decision diagnostics to the Bridge execution trace and Watchdog status.
- Bumped Tracker Bridge to V177; Protocol V2 is unchanged.
- Retained all R30 report alignment and accounting behavior.

## 1.114-R30

- Moved Overall name bolding and dot enlargement into nested HTML elements.
- Kept the outer Name, Dot, and State cells at normal font metrics, preventing
  `font-size:2em` from doubling the physical width of the `4ch` Dot column.
- Added a regression test that rejects enlargement of the fixed-width dot cell.
- Retained R29's fixed component columns, unified `(no rows)` output, Tracker
  Bridge V176, and Protocol V2.

## 1.114-R29

- Replaced space-dependent System Status HTML with explicit fixed-width Name,
  Dot, State, and Value spans, preventing iOS Mail bold metrics and the different
  `[OK]`/`[X]`/`[?]`/`[!]` marker lengths from moving later columns.
- Kept the double-size Overall dot in the exact same fixed Dot column as every
  component status marker.
- Changed empty Open Positions output from `No open positions.` to `(no rows)`,
  matching Accounts and Recent Logs while retaining monthly Realized P/L lines.
- Retained Tracker Bridge V176 and Protocol V2 unchanged.

## 1.114-R28

- Unified identity, System Status, Latest Activity, and Accounts column geometry.
- Trimmed imported Accounts cells and right-aligned numeric columns so signed
  and unsigned values end at the same character position.
- Emphasized `OVERALL STATUS` with bold text, a double-size fixed-width dot, and
  separation from the component rows; removed the duplicate state value.
- Replaced empty Open Positions column headings with `No open positions.` while
  retaining account-specific current-month Realized P/L lines.
- Retained Tracker Bridge V176, Protocol V2, recovery, and authentication behavior.

## 1.114-R25

- Replaced Overall/System Status HTML tables with protected one-line 15 px
  preformatted sections and fixed-width colored state markers.
- Added optional Bridge V175 `position_history` capture at the exact verified
  V147 page offset without changing Protocol V2 or core Tracker health logic.
- Added current-month known-currency Realized P/L below the Open P/L column.
- Added DMY/MDY/YMD parsing, Windows-locale fallback, `[Tracker] date_order`
  override, and fail-closed invalid-date handling.
- Added date, monthly-total, color, and mobile-layout regression coverage.

## 1.114-R24

- Replaced the R23 multi-line Open Positions cards with one non-wrapping line
  per position, using the same 15-pixel preformatted HTML style as Accounts and
  Recent Logs.
- Selected the column order Symbol, Open P/L, Side, Qty, Average Price, Native
  Value, Account, Profile, and Last Update.
- Put every known-currency total directly below the second-column Open P/L
  detail values while preserving complete green/red coloring and alignment.
- Retained R22 Tracker recovery and stale-state corrections unchanged. Tracker
  Bridge remains internal V174 and Protocol V2 remains unchanged.

## 1.114-R23

- Replaced the wide HTML Open Positions table with normal-width cards after an
  iOS Mail capture confirmed that it scaled the fixed 1100-pixel table down.
- Kept every card and field at the report's 15-pixel monospaced size and allowed
  values to wrap instead of widening the message viewport.
- Preserved all nine position fields, known-currency Open P/L totals, and full
  green/red profit-value coloring.
- Retained R22 Tracker recovery and stale-state corrections unchanged. Tracker
  Bridge remains internal V174 and Protocol V2 remains unchanged.

## 1.114-R22

- Scoped Bridge recovery mode to the active bounded exact-profile scan; a
  failed scan no longer suppresses normal CATPTTabView discovery indefinitely.
- Added a 30-second positive/negative candidate-cache lifetime so restored
  normal discovery cannot become a repeated process-wide memory scan.
- Preserved all Watchdog retry/recovery outcomes instead of reporting only the
  final `cooldown` result.
- Added a configurable 10-minute stale-data Attention interval before Tracker
  monitoring escalates to Critical.
- Separated Last Tracker attempt from Last complete snapshot in the Dashboard
  and Status Report.
- Gave the HTML Open Positions table an explicit 1100-pixel width, non-wrapping
  cells, and horizontal scrolling so iOS Mail does not shrink its 15-pixel text.
- Bumped Tracker Bridge internal build to V174; Protocol V2 is unchanged.

## 1.114-R21

- Added an optional 200-row `monitoring_logs` Bridge section while retaining the
  existing ten-row Recent Logs display section.
- Changed BrokerMonitor and LogAlertEngine to consume the extended live history.
- Added a regression test matching the observed Saxo sequence: an older
  disconnection, a newer successful connection, and more than ten later
  unrelated UIC warnings must result in Broker `Connected`.
- Bumped Tracker Bridge internal build to V173; Protocol V2 is unchanged.
- Retained R20 self-recovery and stale-data labeling plus the complete R19 report
  appearance correction.

## 1.114-R20

- Added one bounded Bridge-local cache refresh and fresh scan for incomplete,
  compatibility-authorized Tracker snapshots; Bridge internal build is V172.
- Changed Watchdog retry handling so parsed partial snapshots no longer count as
  completed reads.
- Added in-memory last-good Tracker tables with explicit STALE timestamping while
  preserving current Critical health.
- Prevented stale Recent Logs from entering broker and log-alert engines.
- Added a prominent stale-data warning to plain-text and HTML reports.
- Retained the complete R19 mobile Open Positions table appearance correction,
  R18 Open P/L placement/colors, Protocol V2, and the R16 diagnostic.

## 1.114-R19

- Replaced the Open Positions `<pre>` block in HTML emails with a real HTML
  table to prevent mobile clients from shrinking a wide fixed-width line.
- Enforced the report's 15-pixel monospaced font on the table and every cell.
- Added mobile viewport metadata and disabled automatic mobile text resizing.
- Added a width-constrained horizontal-scroll container around the table.
- Allowed Profile and Last Update cells to wrap while preserving non-wrapping
  numeric cells and column alignment.
- Retained R18 Open P/L placement and green/red coloring unchanged.
- Added mobile table structure and typography regression tests.
- Retained Bridge V171 and Protocol V2.

## 1.114-R18

- Moved every known-currency Open P/L total into the Open Positions table so
  the amount is directly below the individual Open P/L values.
- Added green HTML styling for complete positive Open P/L cells, including the
  currency symbol/code and optional plus sign.
- Added red HTML styling for complete negative Open P/L cells, including the
  currency symbol/code and minus sign.
- Applied the same styling to individual values and totals in Status Reports
  and in status reports embedded in alert messages.
- Removed the Native Value total explanation line from the report.
- Added regression coverage for column placement and positive/negative colors.
- Retained the R17 currency aggregation rules, Bridge V171, and Protocol V2.

## 1.114-R17

- Ended the search for the unresolved Average Price/native currency.
- Added per-currency Open P/L totals based only on unambiguous currency evidence
  already present in each visible Open Positions cell.
- Added EUR recognition from the euro sign and support for explicit three-letter
  currency codes.
- Added fail-closed handling for ambiguous currency symbols: affected rows are
  excluded from totals and reported as not totalled.
- Kept Native Value as a per-row value and intentionally left its total disabled.
- Added a Status Report regression test for EUR grouping and dollar ambiguity.
- Retained Bridge V171, Protocol V2, and the R16 Position CCY diagnostic action.

## 1.114-R16 (research)

- Bumped Tracker Bridge internal build from V170 to V171; Protocol V2 and command 50 remain unchanged.
- Replaced the active broad ABI candidate search with fingerprint-scoped verification of ATCenterProxy vtable RVA `0x44D518`.
- Added exact target-RVA and code-signature gates for Quantity, Average Price, Open P/L, CurrencyCode/CurrencyLetter, CurrencyLetterRPL, and Realized P/L.
- Added direct reads of object fields `+0x1A8`, `+0x1B0`, `+0x1B8`, and `+0x1C8` only after the fingerprint gate passes.
- Added bounded MSVC x64 `std::wstring` decoding and strict currency validation at object offsets `+0x308` and `+0x328`.
- Added unique row correlation using Quantity and Average Price, plus Open P/L delta reporting.
- Added staged exact-vtable discovery: known-anchor direct scan, anchor pointer-reference scan, and bounded process-data fallback.
- Corrected PriceScaleCode receiver semantics: it uses a separately queried interface, not the position interface's own `+0x60` slot.
- Kept the action read-only; no undocumented MultiCharts function is called.

## 1.114-R15 (research)

- Bumped Tracker Bridge internal build from V169 to V170; Protocol V2 and command 50 remain unchanged.
- Replaced object-instance candidate limiting with unique-vtable grouping.
- Added all-module target capture, bounded direct-thunk following, module-relative RVAs, and generic runtime-function boundaries.
- Added `RDX` output-pointer ABI evidence and target classifications: `COMPATIBLE`, `PLAUSIBLE`, `UNKNOWN`, and `REJECTED`.
- Added explicit rejection of the R14 false-match pattern: trivial `this`-field getters that ignore the required output pointer.
- Added ABI-aware vtable ranking, bounded source-path reporting, reference samples, and limit-sensitive `PARTIAL` checkpoints.
- Kept the action read-only; no undocumented MultiCharts function is called.

## 1.114-R14 (research)

- Bumped Tracker Bridge internal build from V168 to V169; Protocol V2 and command 50 remain unchanged.
- Added automatic verification of the seven extractor vtable-dispatch offsets.
- Added a bounded known-anchor interface-object search using the six confirmed semantic slots.
- Added target-module, RVA, runtime-boundary, and unique target-code evidence.
- Kept the action read-only; no undocumented MultiCharts function is called.

## 1.114-R7 (research)

- Bumped Tracker Bridge internal build from V161 to V162; Protocol V2 and command 50 remain unchanged.
- Added an unconditional process-wide stride-table scan with a 3 GiB byte budget and 150-second deadline.
- Kept the R6 symbol-bearing independent position records as a parallel research route.
- Added process-wide deduplicated back-reference scanning with a 3 GiB budget, 120-second deadline, and 4096 unique-hit cap.
- Expanded record-neighborhood inspection substantially for strings, pointers, integers, and numeric fields.
- Corrected checkpoint status to `PARTIAL` when the validated table phase remains incomplete.
- Preserved the read-only safety boundary and prohibition on unknown MultiCharts calls.

## 1.114-R6 (research)

- Bumped Tracker Bridge internal build from V160 to V161; Protocol V2 and command 50 remain unchanged.
- Added strict validation of the live stride-`0x30` position table across every visible row.
- Deduplicate ownership references by field address and pointer value before result limiting.
- Added complete per-row owner-pointer coverage and stride-`0x90` owner-record grouping.
- Added bounded pointer/string inspection around each unique owner field.
- Preserved the read-only safety boundary and prohibition on unknown MultiCharts calls.

## 1.114-R3 (research)

- Replaced R2's null `ITC_TradeInfo -> +0x98 -> +0x10E0` record-root dependency with dynamic read-only row correlation.
- Bumped MCST Tracker Bridge internal build from V157 to V158; public product version remains 1.0 and Bridge Protocol remains V2.
- Kept protocol command 50 unchanged while changing its implementation to R3 dynamic correlation.
- Added bounded pointer-graph discovery starting from Tracker roots, Open Positions page, and grid objects.
- Added bounded fallback scanning of readable private/mapped process data regions when root-reachable regions do not correlate all rows.
- Candidate discovery now starts from the visible Average Price and requires the visible Quantity nearby; displayed Open P/L is additional confidence evidence.
- Added per-candidate small-integer, pointer-string, indirect-string, and nearby-double diagnostics to help identify native and P/L currency fields.
- Added cross-row relative-offset frequency reporting so stable layouts can be distinguished from one-row coincidences.
- Replaced full-image diagnostic-string scanning with PE section-by-section scanning for `CurrencyCode`, `CurrencyLetter`, `CurrencyLetterRPL`, and related Open Positions getter names.
- Added raw RIP-relative reference diagnostics for the discovered extractor-name strings without calling any unknown MultiCharts internal function.
- Preserved the fail-closed fingerprint gate and research-safe suppression of multi-currency aggregate totals.

## 1.114-R2 (research)

- Upgraded Developer Mode `Position CCY` from the broad R1 structure probe to focused row/record correlation.
- Added Bridge Protocol V2 command 50, `CapturePositionCurrencyDirectResearch`.
- Bumped MCST Tracker Bridge internal build from V156 to V157; public product version remains 1.0 and Protocol remains V2.
- Correlates visible Open Positions rows with the mapped `ITC_TradeInfo -> +0x98 -> +0x10E0` position-record storage using quantity and Average Price.
- Records separate evidence for native/instrument currency and displayed Open P/L currency rather than assuming they are the same.
- Inspects the current record hypothesis around `Qty +0x60`, `Average Price +0x68`, `Open P/L +0x70`, and currency candidates beginning at `+0x78`.
- Records diagnostic method-name evidence for `CurrencyCode`, `CurrencyLetter`, and `CurrencyLetterRPL` without calling unknown MultiCharts functions.
- Preserves the R1 safety behavior: per-position `Native Value` only, with aggregate Position Value and Open P/L totals disabled until currency normalization is verified.

## 1.114

- Corrected the Tracker Bridge Host compatibility-database path construction so the Release x64 source compiles cleanly with `std::filesystem::path`.
- Removed the Watchdog local-variable shadowing warning in the Tracker Capture command handler.
- Added exact-fingerprint Tracker compatibility-profile support for `ATOnPTracker.dll` in the production Tracker Bridge reader.
- Added Tracker layout fields to the shared `MCST-Compatibility.ini` schema and kept unknown-build policy fail-safe.
- Added automatic disabled `Candidate.ATOnPTracker-*` sections for new unverified Tracker module fingerprints; candidate sections are never selected by production code.
- Added `ATOnPTracker.dll` PE timestamp and image size to detected MultiCharts diagnostics.
- Added separate AutoTrading and Tracker compatibility-profile names to `[DetectedMultiCharts]` and Status Report diagnostics.
- Added compact Developer actions: `Tracker Capture`, `Open Compat`, and `Reload Compat` alongside the existing AutoTrading research controls.
- Added runtime profile reload behavior so a verified Tracker profile can be put into service without recompiling MCST.
- Replaced the ambiguous combined CATPTTabView/ATOnPTracker read error with subsystem-specific compatibility and layout diagnostics.
- Updated Tracker Snapshot health/activity handling so a partial or unavailable Tracker reader is not reported as a fully successful snapshot.
- Bumped MCST Tracker Bridge internal build from V155 to V156 while preserving public product version 1.0 and Bridge Protocol V2.
- Updated public documentation and release validation for the generalized MultiCharts Internal Compatibility Framework.
- Refreshed the Windows INI profile view before runtime configuration reloads so manually edited settings are read immediately.
- Added configuration revision tracking to prevent an in-flight refresh that started before Reload Settings from restoring stale AutoTrading limits or other settings.
- Applied the same generation-safe reload behavior after configuration-panel saves.
- Preserved AutoTrading alert state across manual INI reloads to avoid duplicate alerts while still recognizing threshold-crossing transitions.
- Added calculated-width formatting for Accounts, Open Positions, and Recent Logs Status Report rows.
- Kept the final Recent Logs message field flexible while preserving a consistent aligned starting position.
- Added the derived `Position Value` column to Open Positions using absolute quantity multiplied by average price.
- Added a final `TOTALS` row with combined Position Value and combined Open P/L.

## 1.111

- Removed the redundant `RECENT ACTIVITY` section from the Dashboard.
- Kept `LATEST ACTIVITY` as the single user-facing activity summary.
- Preserved internal activity/event tracking and production monitoring logic.
- Updated the User Guide and release metadata to match the simplified Dashboard.

## 1.110

- Added a compact, lower-height Developer Mode toolbar with centralized layout geometry for future compatibility research controls.
- Added provider-aware `Password / App Password` guidance without renaming the existing `smtp_password` INI key.
- Documented MCST's self-documenting INI behavior: missing known settings are written with safe defaults while user-specific values and secrets are not invented.
- Expanded compatibility documentation from an AutoTrading-specific view to a general MultiCharts Internal Compatibility Framework.
- Added detected `Charting.dll` fingerprint information to `[DetectedMultiCharts]` diagnostics.
- Reworked public documentation for distribution and consolidated release history into this changelog.
# 1.114-R26 - Account P/L and Self-Recovery

- Calculates current-month Realized P/L separately for every account visible
  in Accounts and excludes all other Position History accounts.
- Removes the combined monthly Realized P/L total across accounts.
- Moves Overall into the first aligned System Status row.
- Adds bounded Windows UI Automation and a dedicated-window title match for the
  Saxo/MultiCharts OpenAPI authentication alert without retaining OAuth data.
- Tracker Bridge V176 supplies the verified V147 CATPTTabView vtable RVA
  `0x1D78C8` and structurally validates targeted recovery candidates.
- Keeps Bridge Protocol V2 unchanged.
# 1.114-R27 - UI Automation Header Fix

- Fixes Windows SDK 10.0.26100 compilation of `BrokerAuthDetector.cpp` by
  including COM/OLE declarations before `UIAutomation.h`.
- Removes `WIN32_LEAN_AND_MEAN` from that translation unit so the SDK's COM
  provider and client interfaces have their required base declarations.
- Retains all R26 behavior and Tracker Bridge V176 / Protocol V2 unchanged.

## 1.22.10
Guided three-chart passive research 0.580; population, physical aliases, per-process counts and control capture.

## 1.22.78
See CHANGELOG_1.22.78.md for research mode and limitations.
