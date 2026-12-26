# MCST 1.22.83 Research Source Candidate

Tracker Bridge V204, Protocol V2. Explicit Tracker UIA/MSAA research only; native unknown-build calls and unapproved UIA promotion are blocked. Only exact verified AutoTrading profiles and complete process populations are accepted; unique candidate research remains read-only. No EXE/DLL binaries are included. Native Windows/MSVC and live MC tests pending.

﻿# MCST 1.22.76 Research Source Candidate

Independent ECB HTTPS reference-rate worker and persistent cache, with read-only Legacy MC historical rates. Tracker Bridge V199, Protocol V2. Existing automatic passive AutoTrading discovery and unique candidate safeguards are unchanged. No EXE/DLL binaries are included. Native Windows compilation and offline/VPS acceptance are required.

Read TESTI_1.22.76.txt and UPDATE_1.22.76.md.

Previous release notes:

# MCST 1.22.75 Research Source Candidate

Position History dot clocks and exact ordering of closed trades / open P/L samples fixed.
Read-only replay of the supplied database confirms the corrected combined total.
Tracker Bridge V199, Protocol V2. Existing automatic passive AutoTrading discovery
and unique candidate safeguards are unchanged. No EXE/DLL binaries are included.
Read TESTI_1.22.75.txt and UPDATE_1.22.75.md. Windows/live MC validation remains required.

Previous release notes:

# MCST 1.22.74 Research Source Candidate

Month realized + open keeps all still-unconverted currency components.
Historical charts mark partial FX, and Open Positions explains peak/drawdown separately.
Current-month FX queue priority and completed/obsolete-job pruning are corrected.
Tracker Bridge V199, Protocol V2. Existing automatic passive AutoTrading discovery
and unique candidate safeguards are unchanged. No EXE/DLL binaries are included.
Read TESTI_1.22.74.txt and UPDATE_1.22.74.md. Windows/live MC validation remains required.

Previous release notes:

# MCST 1.22.73 Research Source Candidate

Tracker Bridge V199, Protocol V2. No EXE/DLL binaries are included.
The existing automatic passive AutoTrading discovery and unique candidate safeguards remain unchanged.

This candidate adds Watchdog-wide EUR/USD reporting selection, including live changes,
Closed/Open/History charts and print/export plus status/heartbeat report rendering.
Raw trade records, instrument prices and stored native samples are preserved.
Missing FX stays in its source currency; target subtotals are partial. Stale current FX
can retain the last known amount and is explicitly marked. Historical daily requests
are persisted in reporting_fx_v1 and are never replaced with current FX.

Open Settings now offers Reporting currency and the existing INI editor.
[Reporting] currency=EUR or USD persists the selection. Leaving it blank preserves
native currency views until the user chooses. [Dashboard] refresh_seconds also requests
the Host service interval (1–3600 s Host support; Dashboard keeps its existing bounds).
The new Host limits work per callback and uses ID-bound atomic claims.

The new DLL and PowerLanguage indicator must be installed together. Windows/MSVC
compilation, PL compilation and a live MC rate/date test remain required.
Read TESTI_1.22.73.txt before installation. This candidate has not been installed or published.

Previous release notes (unchanged):

# MCST 1.22.72 Research Source Candidate

Watchdog-only report update; Tracker Bridge V198, Protocol V2 unchanged. No EXE/DLL binaries are included. The existing automatic passive AutoTrading discovery and unique candidate safeguards are unchanged.

## 1.22.72 (Windows verification pending)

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

# MCST-Watchdog 1.22.60 / Tracker Bridge V198 unchanged

- Performance History merges stored reported Position History events with open/stop samples; old accounts can show realized history without samples.
- Closed periods show only realized totals in cards/summary; historical combined and stop curves remain.
- Excluded rows, date-only events and fallback counts are reported. No database reset or schema change.
- Reported P/L is provisional; no FX conversion or synthetic open history.

# MCST-Watchdog 1.22.59 / Tracker Bridge V198 unchanged

Development candidate based on 1.22.58 Preview 3. Wider responsive Performance History, aligned six year/month cards, stacked optional curves, summary and legend, persistent observed broker/account catalogue, month selection, visible individual samples, print/export and settings persistence. See TESTI_1.22.59.txt for limitations and Windows acceptance.

# MCST-Watchdog 1.22.57 / Tracker Bridge V198 unchanged

MSVC build fix: rename small variable and explicitly convert chart coordinates to long double. No intended functional changes.

# MCST-Watchdog 1.22.56 / Tracker Bridge V198 unchanged

Currency-aware realized and open totals. From 1.22.55 replace only the Watchdog EXE. See TESTI_1.22.56.txt. Earlier notes follow.

# MCST-Watchdog 1.22.55 / Tracker Bridge V198 – see TESTI_1.22.55.txt

Rebuild and replace both binaries. Earlier notes below are historical.

# MCST-Watchdog 1.22.54 – Open Positions, V197 stop sample (see TESTI_1.22.54.txt)

# MCST-Watchdog 1.22.53 – QuoteManager research cache (see TESTI_1.22.53.txt)

# MCST 1.22.52 Research Source Candidate

Tracker Bridge V197; Protocol V2. No EXE/DLL binaries are included.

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

# MCST 1.22.51 Research Source Candidate

Tracker Bridge V197; Protocol V2. No EXE/DLL binaries are included.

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

# MCST 1.22.49 research source candidate

Developer Instrument Scan inventories exposed Tracker page fields without fixed production column schemas. Saves the existing Bridge snapshot alongside raw UI headers/cells and per-page errors. Selects recognized tabs and attempts restoration; isolated 90-second worker prevents a provider hang from blocking Watchdog. Portable packaging includes the script.

This does not prove all private instrument metadata is available. Hidden columns and filtered rows are not enumerated, native instrument metadata discovery is unchanged, and no inferred values are promoted into calculations. No trading strategy changes. No Windows binaries are included or runtime-verified.


1.22.72: Current account summaries retain all reported currencies and use fresh live positions instead of historical open samples. Windows user decimal separator is used for generated display/print numbers; original data and invariant storage/export are unchanged. See UPDATE_1.22.72.md.


1.22.72: Shared currency recognition in CurrencyPolicy.h for all reported money and entry-price paths. Bare $ is USD; euro sign is EUR; explicit codes such as CAD take priority for dollar symbols. Status report open/month totals now include these amounts and normalize symbols to codes in report copies. Parenthesized losses remain negative and render red. Original Tracker records and invariant persistence remain unchanged. See UPDATE_1.22.72.md.


1.22.72: Closed Positions account summary cards now retain every reported currency, including today's USD loss while an EUR chart is selected. Today, month, selected range and print/PDF use the shared realized grouping. Chart/table currency is labeled separately. Closed views reload on tab entry and when stored data changes (30-second throttle), preserving chart/month/sort/scroll/report mode. See UPDATE_1.22.72.md.


1.22.72: Open Positions retains last-known positions and numeric P/L during failed or transient empty/partial reads. Values remain visible in cards/bars/table/print and are marked stale with the last confirmation time. Disappearance requires two independent successful reads at least one second apart from the same MC process/account. Unconfirmed or cached values are never written as fresh history samples. Includes a bounded OpenPositionReads.log transition diagnostic. See UPDATE_1.22.72.md.
