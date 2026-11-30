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

Build Release x64 in Visual Studio 2022. Stop MC before replacing the loaded DLL; update both EXE and Bridge, restart, verify V194, then use Test Tracker. Compare returned non-empty rows, not allocated capacity. Copy results copies to the clipboard. See PAIVITYS_1.22.29_FI.md for Finnish instructions.

Validated with mocked Win32/MC: the entire three-page 10000-slot workflow through profile save; sparse late data; yielding; aggregate payload rejection; total deadline; disconnect; previous rejection and persistence tests. No native Windows/MSVC/MC validation or prebuilt binaries. This removes the observed capacity blocker; it does not assert that private ABI calls work on the actual host.

## Earlier release notes (historical)

# 1.22.27 — Tracker anchor diagnostics

Diagnostic-only update to 1.22.26, Bridge V194. No ABI offsets, row limits, accepted fingerprints, getter identity, or profile authorization rules changed. Existing guided profiles retain minimum_bridge_build=191.

Guided preflight now reports the first failed anchor independently: page/grid pointer read or null, grid vtable mismatch, getter pointer mismatch, mirrored row reads/mismatch, actual capacity overflow, or getter code identity. Evidence includes PID, page index, addresses, expected pointers, and decimal/hex row values. Rejected anchors never invoke the private getter or write profiles.

Build Release x64 with Visual Studio 2022. Replace both EXE and Bridge DLL with MC stopped, restart MC, verify V194, then run Test Tracker preflight and paste Copy results. Clipboard output is not a saved research file. This release diagnoses the reported Accounts rejection; it does not claim native compatibility is fixed.

# MCST 1.22.29 GitHub Publication-Ready Package

Tracker Bridge V194; Protocol V2. No EXE/DLL binaries are included.
Retains automatic passive AutoTrading discovery and its unique candidate gate.

## Guided functional Tracker validation

- Test Tracker now opens a functional wizard instead of offering passive dumps.
- Uses the existing no-live-trading test host; no isolated-VM/environment opt-in.
- Preflight checks selected MC PID, Bridge V194, exact current DLL fingerprint,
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
- Aligns the source publisher/portable package/workflow version with 1.22.29.

The recipe supports the supplied 0x6B0349D7 / 3354624 DLL only. Screen comparison
is explicitly manual when accessibility does not expose the tables. Functional
validation does not statically prove all private-function side effects. All MC
instances sharing the profile must load Bridge V194. Windows/MSVC build and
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
