# MCST-Watchdog 1.22.85

Bridge V206, Protocol V2. Automatic native layout research; exact-image guarded isolated paper test, no new production authorization. See TESTI_1.22.85.txt.

# MCST-Watchdog 1.22.84

Bridge V205, Protocol V2. Unified isolated PowerLanguage telemetry candidate. One new read-only Signal, a local research window and bounded atomic snapshot transport. Read TESTI_1.22.84.txt before installation. No production authorization for MC 17.0.30625.400; prior supported exact profiles retained.

Previous documentation:

# MCST-Watchdog 1.22.83

Bridge V204, protocol V2. Read-only Tracker accessibility research (UIA/MSAA) plus exact verified AutoTrading compatibility gating. See Docs/MC17.3-Accessibility-Research.md, TEST_REPORT_1.22.83.md and CHANGELOG_1.22.83.md. Production compatibility with MC 17.0.30625.400 is not yet established.

# MCST-Watchdog 1.22.76

Independent ECB daily-reference FX reporting. EUR/USD conversions no longer call MultiCharts currency functions. Existing Bridge V199 is compatible with the **new metadata-only Host**. Do not reinstall the earlier FX-calling Host. Read TESTI_1.22.76.txt and UPDATE_1.22.76.md.

Previous documentation:

# MCST-Watchdog 1.22.75

Historical timestamp and within-minute accounting correction.
Includes 1.22.74 reporting-currency fixes. Read TESTI_1.22.75.txt and UPDATE_1.22.75.md.
Existing Bridge V199 and the corrected USD/EUR Host remain compatible.

Previous documentation:

# MCST-Watchdog 1.22.74

Month realized + open and historical-chart coverage fix.
Read TESTI_1.22.74.txt and UPDATE_1.22.74.md before testing.
Existing Bridge V199 and the corrected USD/EUR Host remain compatible.

Previous documentation:

# MCST-Watchdog 1.22.73 / Tracker Bridge V199

Reporting currency candidate: see TESTI_1.22.73.txt and UPDATE_1.22.73.md.
Choose EUR or USD at Open Settings > Reporting currency, or Open Positions > Report currency.
The selection is global and can change while running. Raw records are preserved.
This is a source candidate; Windows and MultiCharts verification are still required.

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

# MCST-Watchdog 1.22.50 source candidate

See Docs/UPGRADE_1.22.50.md for instrument field research. Automatic Bridge functionality from 1.22.48 is retained; see Docs/UPGRADE_1.22.48.md for its coverage limits. Windows/MSVC and MultiCharts runtime verification remain pending.
