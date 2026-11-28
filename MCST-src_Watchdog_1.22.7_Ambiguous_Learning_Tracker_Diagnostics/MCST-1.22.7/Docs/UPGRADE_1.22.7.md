# MCST-Watchdog 1.22.7 upgrade and acceptance

Copy the CONTENTS of MCST-1.22.7 into the existing solution root. Reload/reopen
MCST.sln, rebuild Release/x64, run MCST-LogicTests.exe and the release checks.
Stop Watchdog before replacing the installed executable. Confirm version 1.22.7
and retain both user INI files. Tracker Bridge V183 and Protocol V2 are unchanged.

## Changes

### Controlled AutoTrading learning

- The normal guided workflow still starts with one suitable test chart ON and
  performs OFF, ON, OFF, ON captures.
- If more than one field passes the strict evidence checks, no profile is saved.
  The same learning session remains active and asks for up to four additional
  alternating captures, without discarding the baseline or earlier snapshots.
- The existing nine-snapshot maximum remains in force. If ambiguity remains at
  that limit, no profile is saved and the result is reported as ambiguous.
- The guided workflow writes the full research report to `C:\Temp\MCST-Watchdog\AutoTradingResearch.txt` and opens it when finished. The report lists the strictly verified candidates with RVA, offset,
  exact transition count, direction counts, object count and process count.
- Profile saving still requires exactly one candidate to pass the unchanged
  controlled-learning acceptance policy. No candidate is selected by ranking.

### Tracker Snapshot diagnostics

- The Tracker Snapshot detail now exposes Accounts, Open Positions and Recent
  Logs section status, row count, successful/attempted calls and section reason.
- It also exposes pages_ok, pages_failed and seh_failures.
- This is diagnostic-only. It does not change Tracker compatibility acceptance,
  memory access, Bridge protocol, or the rule that unknown layouts fail closed.
- The screenshot's zero-row payload alone is not enough to determine the runtime
  cause. Use the expanded details / Tracker Capture report to identify which
  section or compatibility stage is failing on the actual MC17 instance.

## Windows acceptance (required; not run in this environment)

1. Run guided learning on a controlled MC17 test chart. Confirm first five
   snapshots produce four transitions and an ambiguous result retains the session.
2. Confirm the next OFF/ON prompts append snapshots 6–9 rather than restarting.
3. Confirm exactly one verified candidate saves a profile; zero or multiple
   candidates never save one. Confirm a persistent ambiguity at snapshot 9
   terminates without profile changes.
4. Open Tracker Snapshot details and verify all three section statuses, call
   counters, reasons and page/SEH counters are visible and useful.
5. Confirm the existing supported MC16 profile and other Watchdog features
   behave identically. Verify Bridge V183 / Protocol V2 remains unchanged.

This source package has portable policy tests and static source validation.
It is not an MSVC-built or live-tested Windows release until the checks above
have been completed on Windows with MultiCharts.
