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

Build Release x64, stop MC before replacing EXE/DLL, restart and verify V195. Re-run Test Tracker for Accounts, Open Positions, Recent Logs AND Position History; compare/confirm all four and save. Then allow normal collection and open Trading Performance, choose dates/account/profile and Refresh / Calculate. Do not delete INIs or TradingData. Historical balance snapshots cannot be reconstructed retrospectively. Check MC's own History range; complete monthly trade coverage is not certified. See PAIVITYS_1.22.31_FI.md for detailed instructions and limits.

Validated: source/package checks; four-page guided and actual UI implementation harnesses with Windows/MC substitutes; normal full History late-row retention; old profile preservation; actual monthly collector/report harness with SQLite dispatch substitutes; money/date tests; real SQLite execution of production migration/update/dedup/rollback SQL. Component ASan/UBSan checks passed with leak detection disabled. No native Windows/MSVC build or actual MC History validation was run. Source package only.

## Earlier release notes (historical)

# MCST-Watchdog 1.22.29 / Bridge V194 — confirmation and results export

Fix the guided Tracker UI workflow after the successful 1.22.28 native read test. Retain per-page observed row counts and comparison checkboxes across page changes and rejected confirmations. Display the full read's non-empty row count. Supply the exact reference cell from that same complete result through a read-only field, avoiding retyping/encoding/control-character mistakes; explicit manual comparison and the observed row count are still required.

Show named page stages, detailed Confirm rejection reasons, and an actionable list of Save blockers beside Recheck and save profile. Empty Positions is supported with observed count 0; all-empty sessions remain blocked. Restarting an active test asks before discarding progress. The existing cell/row/full-table/manual-confirm/repeated-read/profile-enable safeguards are retained. Profile minimum bridge build remains 191.

Copy results retries a busy clipboard asynchronously and reports success or failure. Save results... provides a user-selected UTF-8 text file with confirmation states, counts, cached page results and bounded history; creation, short write and flush failures are reported. No automatic research dumps. Export remains available after successful profile save. Confirm/Save occupy one button row, export/Close a second row, with separate status/error text.

Build Release x64 with Visual Studio 2022; replace EXE and loaded Bridge DLL with MC stopped, then restart and verify V195. Follow PAIVITYS_1.22.31_FI.md. Normal monitor, AutoTrading, process classification, native offsets and 1.22.28 chunked capacity-aware scans are unchanged. Comdlg32.lib is linked explicitly for the new save dialog.

Validation: source/package checks, portable policy tests, actual UI implementation component harness with Win32/transport/clipboard/file-dialog substitutes, and the Bridge session harness. Tests cover correcting a rejected confirmation; per-page draft retention; exact reference request; two non-empty pages plus empty Positions through enablement/commit; all-empty rejection; clipboard busy/allocation/set failures; file create/short-write/cancel; export after save. Both component harnesses passed ASan/UBSan with leak detection disabled. No native Windows/MSVC or Windows UI test was run; source only.

Test-only MCST.Tests/Win32ValidationMocks must never be added to a Windows product include path. Standalone Linux harness commands are documented in Docs/TESTING_1.22.31.md.

## Earlier release notes (historical)

# MCST-Watchdog 1.22.28 / Bridge V193 — capacity-aware guided validation

Fix the reported 10000-slot Accounts preflight rejection. Accept up to 100000 capacity slots, matching the existing normal reader bound. Do not equate capacity with non-empty data rows. Preflight reports all page capacities before any private getter calls.

Full guided reads visit every slot, including rows after empty gaps, in row-aligned UI callbacks of at most 128 slots, yielding after roughly 50 ms once a row completes. A checked 2-second chunk budget and 120-second page budget bound the scan; a running private call cannot be forcibly preempted. Each chunk rechecks identity and capacity; results are combined only after complete coverage. Escaped text plus row framing is bounded to 3 MiB in aggregate, below the unchanged 4 MiB protocol payload limit. Client waits allow 150 seconds per request and 420 seconds for three commit rechecks; elapsed time and cancellation remain available. Output/audit capacity increased.

Cell, row, full table, manual UI comparison and repeated complete reads still precede profile enablement. No guessed offsets or ABI changes. Existing profiles retain minimum_bridge_build=191. Normal monitoring scan policy, AutoTrading, process classification and Learn MC button conditions are unchanged.

Build Release x64 in Visual Studio 2022. Stop MC before replacing the loaded DLL; update both EXE and Bridge, restart, verify V195, then use Test Tracker. Compare returned non-empty rows, not allocated capacity. Copy results copies to the clipboard. See PAIVITYS_1.22.31_FI.md for Finnish instructions.

Validated with mocked Win32/MC: the entire three-page 10000-slot workflow through profile save; sparse late data; yielding; aggregate payload rejection; total deadline; disconnect; previous rejection and persistence tests. No native Windows/MSVC/MC validation or prebuilt binaries. This removes the observed capacity blocker; it does not assert that private ABI calls work on the actual host.

## Earlier release notes (historical)

# 1.22.27 — Tracker anchor diagnostics

Diagnostic-only update to 1.22.26, Bridge V195. No ABI offsets, row limits, accepted fingerprints, getter identity, or profile authorization rules changed. Existing guided profiles retain minimum_bridge_build=191.

Guided preflight now reports the first failed anchor independently: page/grid pointer read or null, grid vtable mismatch, getter pointer mismatch, mirrored row reads/mismatch, actual capacity overflow, or getter code identity. Evidence includes PID, page index, addresses, expected pointers, and decimal/hex row values. Rejected anchors never invoke the private getter or write profiles.

Build Release x64 with Visual Studio 2022. Replace both EXE and Bridge DLL with MC stopped, restart MC, verify V195, then run Test Tracker preflight and paste Copy results. Clipboard output is not a saved research file. This release diagnoses the reported Accounts rejection; it does not claim native compatibility is fixed.

# MCST 1.22.31 GitHub Publication-Ready Package

Tracker Bridge V195; Protocol V2. No EXE/DLL binaries are included.
Retains automatic passive AutoTrading discovery and its unique candidate gate.

## Guided functional Tracker validation

- Test Tracker now opens a functional wizard instead of offering passive dumps.
- Uses the existing no-live-trading test host; no isolated-VM/environment opt-in.
- Preflight checks selected MC PID, Bridge V195, exact current DLL fingerprint,
  object/window linkage, grid/slot identity and all 356 getter bytes.
- Enforced per-page cell -> row -> full-table -> manual UI-comparison stages.
- Calls run on the Tracker UI thread, with page/time/text/cell guard budgets.
- Incomplete or truncated results cannot pass as full tables. All-empty sessions
  cannot authorize a getter. User enters observed row count and reference cell.
- Repeated full reads before Save; approved profile persists in the loaded Bridge
  directory and takes priority over old isolated trials. Existing conflicting
  enabled profiles are preserved. Normal approved reads also use the UI thread.
- Wizard has cancellable background pipe waits, PID selection, per-page progress,
  scrollable results, explicit Copy and bounded in-memory audit. No automatic dumps.
- Preserves AutoTrading logic, 256 MiB/65,536 budgets, normal process classification,
  broker/log monitoring and existing Trading Performance behavior.
- Aligns the source publisher/portable package/workflow version with 1.22.31.

The recipe supports the supplied 0x6B0349D7 / 3354624 DLL only. Screen comparison
is explicitly manual when accessibility does not expose the tables. Functional
validation does not statically prove all private-function side effects. All MC
instances sharing the profile must load Bridge V195. Windows/MSVC build and
real-MC test are NOT claimed complete in this package.

## Historical release notes

# 1.22.25 / Bridge V190

Offline evidence and isolated trial launcher. See Docs/UPGRADE_1.22.25.md. No production promotion.

# 1.22.24 / Bridge V190 — isolated functional trial

See Docs/UPGRADE_1.22.24.md. Production remains fail-closed; trial requires an isolated VM and explicit opt-in. No automatic promotion.

# 1.22.24 / Bridge V190 — current getter evidence
Exports the exact current getter function body as hexadecimal in the normal compatibility diagnostic after all three page structures agree. Includes RVA and layout offsets. No historical DLL required to collect evidence. No unknown calls, no trust enrollment, no production profile changes. Older connected bridge versions show Attention. UIA fallback unchanged. This is a targeted evidence release, not a restored native reader. Windows build and runtime not tested.

# 1.22.20 - Read-only UI Automation fallback

Attempts visible Accounts and Open Positions grids when native compatibility is unknown. Exact headers, unique matching grid, bounded reads, no tab selection. Empty or incomplete grids rejected. Logs schema probe only; no log alerts from UIA. UIA Accounts are excluded from Trading Performance persistence until validated. Native compatibility remains unverified. Bridge V188 unchanged. Windows build/runtime untested.

# 1.22.19 - Tracker operational validation (Tracker Bridge V188)

Fingerprint-scoped observed RTTI subobject, independent structural revalidation and child-container ownership support. Existing trusted getter witness and two-snapshot persistence gates remain. No automatic approval from research scores. Windows runtime not tested.

# 1.22.19 - Tracker staged validation (Tracker Bridge V188)

Expanded passive research; exact Tracker window ownership required before dynamic page reads; explicit RTTI and page failure diagnostics. Existing getter witness and two-snapshot persistence remain required. History and Orders are research only.

# 1.22.14 – Tracker compatibility diagnostics

Normal-build learning button routes unknown Tracker profiles to passive Tracker research. AutoTrading menu retains guided AutoTrading research. Existing trusted-getter validation and profile caching remain enabled; no unknown getter is authorized. Send the dynamic locator report and status report if validation fails. Trading Performance unchanged.

# 1.22.13 – preliminary Trading Performance

Uses existing verified TrackerBridge sections. Trading Performance tab opens a report window. SQLite via Windows winsqlite3.dll, database in TradingData beside configuration. First observed monthly balance/equity, raw account cells, and dated Position History rows are retained. Reports are provisional, grouped by profile/account/month/currency. Orders ingestion, dynamic headers, execution matching, verified net P/L and charts are not implemented. No change to AutoTrading reader or bridge. Windows build and live testing required.

# Watchdog 1.22.12 / research 0.581

Exact-build MC17 dual passive AutoTrading validation; per-process counts, fail closed on mismatch, changed-only activity. Manual research and other compatibility profiles retained. Windows build and runtime not tested.

### 1.22.19 getter diagnostics
Reports missing or unusable witnesses, candidate function size/hash and common prefix. Exact authorization remains mandatory. No runtime compatibility fix is claimed.

### 1.22.19 / V188
Offline witness import from an independently supported historical ATOnPTracker.dll using Tools/Import-TrackerGetterWitness.py. Exact full-code match remains mandatory. Witness capture from supported live builds now occurs only after a successful nonempty read. No historical DLL is bundled; if the old getter differs, this release cannot authorize the new getter. Stop Watchdog/bridge before importing; backup is automatic. No AutoTrading or Trading Performance logic changes.

## 1.22.19
Without a trusted getter witness, inspect all three page structures and report candidate RVA and row counts; never authorize the unknown getter. Optional Tools/Read-TrackerAccessibility.ps1 explores public Windows accessibility data without selecting tabs. It is not a production fallback. Historical DLL no longer needed for these diagnostics, but private getter authorization still requires independent evidence.

## 1.22.24
Offline current-DLL identity inspection tool; duplicate getter hex suppressed in status report. Bridge V190 unchanged. No new getter authorization or production read test. Existing compatibility gate retained.
