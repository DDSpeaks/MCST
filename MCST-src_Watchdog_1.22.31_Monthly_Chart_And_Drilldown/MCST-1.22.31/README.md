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

# MCST-Watchdog 1.22.31 / Tracker Bridge V195

A working Test Tracker wizard for the user's current no-live-trading Windows test
host: preflight, PID binding, UI-thread single-cell/row/full-table reads, explicit
manual screen comparison, repeated-read checks and persistent profile commit.
No offline VM or trial environment variable is required by this wizard.

Build Release/x64; replace BOTH Watchdog and Bridge, restarting MC to load V195.
Start with [Finnish instructions](PAIVITYS_1.22.31_FI.md) or
[upgrade/acceptance details](Docs/UPGRADE_1.22.31.md).

Only the supplied ATOnPTracker fingerprint 0x6B0349D7 / 3354624 is supported by the
new test recipe. Windows/MSVC and actual MC runtime validation are still required.
The normal unsupported-build reader stays blocked until the user completes and
confirms validation. Existing AutoTrading discovery and counting are retained.

## Historical notes (superseded by the current instructions above)

# 1.22.25 / Bridge V190

Offline evidence and isolated trial launcher. See Docs/UPGRADE_1.22.25.md. No production promotion.

# 1.22.24 / Bridge V190 — isolated functional trial

See Docs/UPGRADE_1.22.24.md. Production remains fail-closed; trial requires an isolated VM and explicit opt-in. No automatic promotion.

# 1.22.24 / Bridge V190 — current getter evidence
Exports the exact current getter function body as hexadecimal in the normal compatibility diagnostic after all three page structures agree. Includes RVA and layout offsets. No historical DLL required to collect evidence. No unknown calls, no trust enrollment, no production profile changes. Older connected bridge versions show Attention. UIA fallback unchanged. This is a targeted evidence release, not a restored native reader. Windows build and runtime not tested.

# 1.22.20 - UI Automation fallback (Bridge V188)

See RELEASE_NOTES.md. Native compatibility remains gated.

# 1.22.19 - Tracker operational validation (Tracker Bridge V188)

Fingerprint-scoped observed RTTI subobject, independent structural revalidation and child-container ownership support. Existing trusted getter witness and two-snapshot persistence gates remain. No automatic approval from research scores. Windows runtime not tested.

# 1.22.19 - Tracker staged validation

Expanded passive research; exact Tracker window ownership required before dynamic page reads; explicit RTTI and page failure diagnostics. Existing getter witness and two-snapshot persistence remain required. History and Orders are research only.

# 1.22.14 – Tracker compatibility diagnostics

Normal-build learning button routes unknown Tracker profiles to passive Tracker research. AutoTrading menu retains guided AutoTrading research. Existing trusted-getter validation and profile caching remain enabled; no unknown getter is authorized. Send the dynamic locator report and status report if validation fails. Trading Performance unchanged.

# 1.22.13 – preliminary Trading Performance

Uses existing verified TrackerBridge sections. Trading Performance tab opens a report window. SQLite via Windows winsqlite3.dll, database in TradingData beside configuration. First observed monthly balance/equity, raw account cells, and dated Position History rows are retained. Reports are provisional, grouped by profile/account/month/currency. Orders ingestion, dynamic headers, execution matching, verified net P/L and charts are not implemented. No change to AutoTrading reader or bridge. Windows build and live testing required.

# MCST

## Package: 1.22.12 — MC17 dual AutoTrading validation

Both Learn MC version and AT Start open the same topmost research window. Enter total ON/OFF counts, then capture baseline, A OFF/ON, B OFF/ON, C OFF/ON and an unchanged control. Use three idle charts in one instance. No background capture or automatic profile activation. Cancel closes the session. Report: C:\Temp\MCST-Watchdog\AutoTradingResearch.txt.

## Package: 1.22.9 — AutoTrading candidate object identity diagnostics

This release adds exact object identity, process/window attribution and per-snapshot state history to the passive AutoTrading research report. It does not change production AutoTrading compatibility or Tracker behavior.

Start with [the upgrade guide](Docs/UPGRADE_1.22.9.md). The source package has
not been built or live-tested on Windows here. Existing settings and compatibility
profiles should be preserved when installing the new binaries.

Unknown Tracker builds need an exact getter witness previously captured on a
trusted build, or an externally verified compatibility profile. The new code
never calls an arbitrary virtual method to guess its ABI. Layout or getter-code
changes can still require further compatibility work. AutoTrading has a guided
OFF/ON learning fallback available without recompilation.

The retained 1.21.8 UI replaces the narrow painted Activity/Email history marker with
a native draggable Windows scrollbar. It supports arrow, page, thumb-drag and
mouse-wheel navigation and hides itself when all session entries fit. It also
retains the dedicated top compatibility strip, the full-width separator and
click-to-read detail bubbles for truncated System Status
and Latest Activity text. It also retains the visible MC compatibility state
and conservative automatic adaptation for nearby MC16/MC17 AutoTrading layouts. A family candidate is
accepted only after passive live validation finds at least two strategy objects,
valid boolean states and no field-read failures. Successful results are cached
under the exact new DLL fingerprint and revalidated on every read. Uncertain
layouts remain unavailable and show `UPDATE REQUIRED` instead of guessed data.

The ordinary `Release|x64` build includes guided learning, hides Developer research controls, and
provides user-focused Help. The separate `ReleaseDeveloper|x64` configuration
produces `MCST-Watchdog-Developer.exe` with the retained passive investigation
tools. The verified MC16 and MC17 profiles, Tracker Bridge V183, Protocol V2,
embedded logo and bounded queue-warning expiry remain included.

The logo is compiled into the executable and requires no separate installed file.
This source package has not been built or run on Windows during preparation.

### Retained features

MCST-Watchdog includes Tracker Bridge V183. When a Tracker object can no
longer be read through its cached route, it first revalidates the most recent
object address, then scans its allocator neighborhood, and finally performs a
bounded process-wide RTTI fallback. Long failure streaks use progressively
longer retry intervals to keep monitoring overhead low.

This source package fixes duplicate Latest Activity events while preserving
genuine events created during an in-flight refresh. Exact duplicates are
identified by timestamp, state, and text; the resulting history is sorted
newest-first and limited to ten entries. The Latest Activity timestamp column
now uses the same starting coordinate as the System Status state column. The
Latest Activity detail column remains aligned to the exact same
starting coordinate as the System Status description column. The shared
alignment applies to Accounts/Uptime details and retained activity-history
descriptions. It retains the original Latest Activity structure: a compact
description on the left, full local date and time in the adjacent value column,
and a wide right-hand detail column. Because activity events do not currently
have a separate detail field, their description is repeated in that wide
column so longer text remains readable. The Developer tools panel is raised ten
pixels to leave a clearly visible gap above the production buttons. Activity
rows remain text-only, uniformly 20 pixels high, and backed by the existing
bounded ten-event history. Monitoring behavior is unchanged.

The new first dashboard row reports process count, UI responsiveness, the
visible `q / s` processing backlog, per-process CPU use, private memory,
handles, GDI/USER objects, and unexpected process disappearance. Checks are
sampled during the existing Watchdog refresh cycle and use bounded reads; no
external heartbeat service or active interaction with MultiCharts is required.

MCST is a Windows monitoring suite for MultiCharts. Its production application, **MCST-Watchdog**, provides an at-a-glance operational view of MultiCharts health, Tracker data, AutoTrading state, broker connectivity, recent-log alerts, scheduled status reports, heartbeat reporting, system resources, and MultiCharts compatibility.

## Current production versions

- MCST-Watchdog: **1.22.9**
- MCST Tracker Bridge: **1.0**
- Tracker Bridge internal build: **V183**
- Bridge protocol: **V2**
- Build target: **Release x64**
- C/C++ runtime linkage: **static `/MT`**

The Tracker Bridge product version, internal build, and protocol version are
separate identifiers. V175 added optional `position_history`; V176 added the
exact verified CATPTTabView vtable anchor; V177 added progressive fast, expanded,
and wide recovery tiers, retained allocation hints, and detailed recovery
diagnostics. V178 moved the tier decision into a shared policy. V179 replaces
the slow expanded/wide targeted retries with validated-hint, optimized targeted,
and bounded process-wide stages. Protocol V2 is unchanged. The retained R16
`Position CCY` action still requires V171 or newer.

## Prebuilt GitHub Release

Pushing tag `v1.22.9` runs the Windows Release x64 build, executes
`MCST-LogicTests.exe`, and publishes a portable ZIP plus its SHA-256 checksum.
The ZIP contains only the Watchdog EXE, Tracker Bridge DLL, PowerLanguage host
files, inert `.ini.example` templates, installation instructions, release
notes, the MIT License, and a package manifest. It contains no active user INI
files, credentials, source code, test binary, or compiler artifacts.

A manual **Build Windows release** Actions run performs the same validation and
uploads a temporary artifact without publishing a GitHub Release. See
`Docs/FIRST_GITHUB_PUBLICATION.md`, `Docs/GITHUB_RELEASES.md`, and
`Docs/PORTABLE_INSTALL.md`.

## License

MCST is released under the permissive [MIT License](LICENSE).

Copyright (c) 2026 Mika Tättäläinen

The license covers this MCST source code and the binaries built from it. It does
not grant rights to MultiCharts, Saxo software, Microsoft Windows, or other
third-party products, trademarks, services, or dependencies.

## Runtime installation

Install the production runtime files in:

```text
C:\MCExtras
```

Principal files:

```text
C:\MCExtras\MCST-Watchdog.exe
C:\MCExtras\MCST-TrackerBridge.dll
C:\MCExtras\MCST-Watchdog.ini
C:\MCExtras\MCST-Compatibility.ini
```

The source tree and documentation may be stored anywhere.

## MultiCharts integration

MultiCharts loads `MCST-TrackerBridge.dll` through the supplied PowerLanguage host. Add `MCST_Tracker_Bridge_Host.txt` as an indicator to one chart in each MultiCharts64 instance that owns an Order and Position Tracker monitored by MCST-Watchdog.

The production Bridge path is:

```text
C:\MCExtras\MCST-TrackerBridge.dll
```

MCST-Watchdog does not load this DLL as a normal EXE dependency. The Bridge runs inside MultiCharts and communicates with Watchdog through Bridge Protocol V2.

## Self-documenting configuration

`MCST-Watchdog.ini` follows a **self-documenting configuration** model. When a known setting is missing, Watchdog writes the setting with its safe built-in default. Invalid Boolean or bounded numeric values are normalized where the configuration contract defines a valid range. This makes the installed INI file a practical reference for the settings supported by that MCST version.

User-specific values and secrets are never invented. Addresses, account identifiers, SMTP usernames, passwords, and App Passwords must be supplied by the user when required.

Position History dates are read with an automatic DMY/MDY/YMD detector. Ambiguous rows fall back to the Windows user locale. A deployment can override that decision explicitly:

```ini
[Tracker]
date_order=auto
```

Accepted values are `auto`, `dmy`, `mdy`, and `ymd`. Invalid or unparseable dates are excluded rather than guessed.

The default Saxo authentication profile also contains:

```ini
[BrokerAuth.Saxo]
title_only_contains=MultiCharts (OpenAPI Web App)
```

This exact dedicated-window title complements URL and page-text matching when
modern Edge does not expose its address bar through ordinary Win32 text. Only
configured match patterns are reported; complete OAuth URLs and credentials are
not retained.

Watchdog also maintains generated diagnostic information such as:

```ini
[DetectedMultiCharts]
product_version=...
file_version=...
product_name=...
executable=MultiCharts64.exe
process_id=...
charting_pe_timestamp=...
charting_image_size=...
atonptracker_pe_timestamp=...
atonptracker_image_size=...
autotrading_compatibility_profile=...
tracker_compatibility_profile=...
last_detected=...
```

`[DetectedMultiCharts]` is application-generated diagnostic output, not a user-maintained settings section.

## Email password / App Password

The `smtp_password` setting is the SMTP credential required by the selected email provider. When the provider supports or requires application-specific passwords, use an **App Password** instead of the normal account password. Gmail normally uses a Google App Password for this style of SMTP authentication. Other providers may use a normal SMTP password, an application-specific password, or another provider-specific credential.

MCST does not intentionally include configured credentials in status reports, alert messages, startup diagnostics, research output, or normal logs.

## MultiCharts Internal Compatibility Framework

MCST separates human-readable version detection from authorization to read MultiCharts internal structures.

- The MultiCharts product/file version is useful diagnostic information.
- `Charting.dll` fingerprinting authorizes build-dependent AutoTrading data.
- `ATOnPTracker.dll` fingerprinting authorizes build-dependent Tracker layout data.
- A changed or unknown fingerprint never authorizes reuse of an unverified profile.

The same `MCST-Compatibility.ini` database is used by Watchdog and the Tracker Bridge. For a new `ATOnPTracker.dll` build, the Bridge records a disabled `Candidate.*` section containing the exact fingerprint. Candidate sections are **never production profiles**. Developer research is used to discover and verify the required layout values, after which an enabled `Profile.*` section can be added.

The **Reload Compat** Developer action forces Watchdog to re-evaluate AutoTrading compatibility and requests a fresh Tracker snapshot. The Bridge re-reads Tracker compatibility data for each snapshot request, so a verified profile can be put into service without recompiling MCST.

See `Docs/COMPATIBILITY.md` for the full profile schema and verification workflow.

## Separate Developer build

The ordinary `Release|x64` user build does not expose Developer Mode or any
research buttons. For maintainer investigations, build:

```text
Configuration: ReleaseDeveloper
Platform:      x64
```

This produces `MCST-Watchdog-Developer.exe`. Its third `Developer Tools` tab
exposes:

```text
AT Start | AT Capture | AT Finish | Tracker Capture | Position CCY | Open Compat | Reload Compat | Help
```

Ordinary users receive user-focused Help and never need these controls.
Developer Help opens a two-pane selectable button-by-button guide. The AutoTrading
research sequence is `AT Start` → change only one chart strategy's AutoTrading
ON/OFF state → `AT Capture` (repeat as needed) → `AT Finish`.
Tracker and compatibility actions are documented individually in `Docs/USER_GUIDE.md`.

## Building

Open `MCST.sln` in Visual Studio 2022 and build:

```text
Configuration: Release
Platform:      x64
```

The production source tree intentionally contains no Debug solution configuration. Before packaging a release, run:

```powershell
.\Tools\Validate-Release.ps1
```

Static validation does not replace a real Windows/MSVC build.

To create the portable package after a successful local build:

```powershell
.\Tools\Build-PortableRelease.ps1
```

## Documentation

- `Docs/INSTALLATION.md`
- `Docs/USER_GUIDE.md`
- `Docs/DEVELOPER_GUIDE.md`
- `Docs/ARCHITECTURE.md`
- `Docs/COMPATIBILITY.md`
- `Docs/FIRST_GITHUB_PUBLICATION.md`
- `Docs/GITHUB_RELEASES.md`
- `Docs/PORTABLE_INSTALL.md`
- `CODING_STANDARD.md`
- `RELEASE_NOTES.md`
- `CHANGELOG.md`
- `BUILD_INFO.txt`

## Engineering language policy

Source comments, identifiers, UI strings, log and error messages, documentation, release notes, and Git commit messages are written in English.

See Docs/UPGRADE_1.22.10.md for guided research 0.580.

### 1.22.24 current getter verification
`python Tools/Inspect-CurrentTrackerGetter.py <current ATOnPTracker.dll> --report <status report>` verifies the current on-disk PE identity, slot, function boundary and captured bytes without loading the DLL. This does not establish ABI or safety. Do not run experimental getter calls on live trading instances. A separate non-trading test environment and independent caller/callee analysis are still required before enabling a new profile.
