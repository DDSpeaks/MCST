# MCST-Watchdog 1.22.26 / Tracker Bridge V191

## What this version does

Test Tracker now opens a working guided validation window. It uses the existing
Windows/MC test environment directly. No offline VM, network-adapter shutdown,
Python setup, special environment variable or trial INI is required for this UI.
It never places orders or changes AutoTrading. Use it while the environment is
in the user's agreed no-live-trading test phase.

This recipe targets the supplied ATOnPTracker build only: timestamp 0x6B0349D7,
image size 3354624, getter RVA 0x13EE40 and its exact 356-byte body. It refuses
other fingerprints or changed code rather than guessing a private function.
This is not universal support for all future MultiCharts versions.

## Build and install

1. Copy the CONTENTS of MCST-1.22.26 into the repository root containing MCST.sln.
   Do not nest another entire source tree inside that repository.
2. In Visual Studio 2022 rebuild Release / x64. Run MCST-LogicTests.exe.
3. Close Watchdog and restart every MC instance when replacing the loaded
   C:\MCExtras\MCST-TrackerBridge.dll. Copy BOTH the rebuilt Watchdog EXE and
   V191 Bridge DLL from bin\Release. Preserve user INI files and AutoTrading profiles.
4. Reopen MC with its existing Bridge host signal, then start the new Watchdog.
   Confirm Watchdog 1.22.26 and Bridge internal V191. All instances sharing the
   compatibility database should use V191; older Bridges cannot enforce V191's
   new UI-thread read path or its minimum-build metadata.

The package contains source, not a prebuilt EXE/DLL. Windows/MSVC and live MC
validation have not been performed in the development container.

## Guided test

1. Open Order and Position Tracker in the MC process you want to test.
2. Click Test Tracker at the top, or AutoTrading row (...) > Test Tracker.
3. Confirm the PID field identifies that MC instance. PID 0 means first reachable
   Bridge; the actual server PID is displayed in the progress line. Use Start /
   restart preflight. This step does not call the candidate GetText function.
4. Preflight verifies fingerprint, object/window linkage, three distinct grids,
   mirrored row counts, slot and all expected getter bytes. Failures identify the
   prerequisite. A missing Bridge requires loading V191 into that MC instance.
5. Select Accounts. Read one cell, then one row, then full table. Repeat for
   Open Positions and Recent Logs. The program enforces the order per page.
6. For each full-table result compare ALL returned non-empty rows and columns
   with the same MC Tracker. ROWS counts non-empty returned rows; include any
   returned header/footer rows in your comparison. Empty slots are scanned but
   excluded from ROWS. The SAMPLE value is the first non-empty cell in that full
   result. Independently enter the corresponding text from MC and MC's observed
   non-empty row count, check the comparison box, and Confirm this page.
   A truly empty table requires count 0, empty sample, and explicit confirmation.
7. Once all pages are compared, choose Recheck and save profile. At least one
   page must contain data. The Bridge repeats all complete reads at least one
   second after the original table reads and checks counts, reference cells,
   object identity and getter bytes again. Dynamic values such as P/L and time
   are not required to freeze between captures; the manual comparison covers
   the displayed sample's full content.
8. The new enabled profile is written beside the ACTUALLY LOADED Bridge DLL in
   MCST-Compatibility.ini, not beside an arbitrary copy of the DLL. Existing
   profiles and settings remain. Close the wizard: Watchdog forces a refresh and
   approved current-build reads run on the Tracker UI thread. Later restart
   Watchdog to confirm profile reuse. The former trial profile cannot shadow the
   completed guided profile.

UI Automation is not used as an independent automatic reference in this version:
prior accessibility probing did not expose usable tables. The explicit manual
comparison is required and recorded; the UI does not claim automatic verification
against the screen. Nor does the test prove every possible private-function side
 effect or all future data states.

## Bounds and cancellation

- Each native read is posted to the selected Tracker UI thread. No normal
  unsupported-build read is authorized before successful profile commit.
- Full validation scans every row slot up to the mirrored capacity, maximum
  4096. It rejects larger capacity, incomplete read, capacity changes, SEH errors,
  output-guard damage, potential cell truncation (2047 chars), and >512 KiB text.
- Eight-second page execution budget, twelve-second UI completion wait.
  The wizard cancels its pipe wait after 25 seconds (45 for the three-page save
  recheck). It remains responsive and offers cancellation. A private call already
  entered cannot be forcibly undone; it can still hang/crash the MC test process.
- Client disconnect is checked between cells and before enabling the profile.
  If Save's response is lost at the write boundary, its outcome may be uncertain:
  inspect/reload the profile before retrying. Do not assume a cancelled wait
  rolls back a write that already completed.
- Cancel/close without Save writes no new profile. A failed partial profile write
  leaves the newly prepared section disabled; an existing enabled conflicting
  guided profile is left unchanged.
- Normal refresh timer is paused while the wizard is open and restored on close.
- Test data stay in memory. Copy results is explicit and the audit text is capped
  at 256 Ki characters. No automatic research dump or temporary image is created.

## Retained behavior

AutoTrading discovery/learning/counts are unchanged, including the 256 MiB per
snapshot and 65,536 candidate budgets. Normal process/window classification,
quiet handling of additional no-window MC processes, broker/log monitoring and
Trading Performance remain. Trial-only data are not promoted into trading data.
The legacy isolated-trial scripts remain optional historical tools; they are not
part of the new wizard and are not needed to use this version.

## Acceptance on the user's Windows test host

- Confirm PID binding and V191; try a PID without a Bridge and verify a clear failure.
- Perform ordered cell/row/full reads and manual comparisons on all three pages.
- Intentionally enter a wrong count or sample: save must remain blocked and
  the input can be corrected without re-running native calls.
- Cancel a session, restart preflight, then complete another session.
- Check nonempty data and any genuinely empty page; all-empty results must not
  authorize a getter. A capacity/budget error must never be reported complete.
- Save, close, force refresh, restart Watchdog and verify profile reuse and correct
  Accounts/Open Positions/Logs. Verify the actual strategy count is unchanged.
- Check minimum/resized window, horizontal/vertical output scrolling and Copy.
