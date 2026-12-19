# MCST-Watchdog 1.22.8 upgrade and acceptance

Copy the contents of MCST-1.22.8 into the existing solution root. Reload/reopen the solution, then build Release x64 in Visual Studio 2022. Stop the running Watchdog before replacing the executable.

## Scope

This version changes only the AutoTrading research report. It does not activate a candidate, alter the production AutoTrading reader, change MC16 compatibility, or change Tracker Bridge V183 / Protocol V2.

## MC17 research procedure

1. Start one AutoTrading research session and toggle only one chart OFF/ON as instructed.
2. Finish and save a copy of `AutoTradingResearch.txt` before starting another session (a new session replaces the previous report).
3. If comparing another chart, start a new session and repeat on that chart only.
4. Send both reports for comparison. Do not approve any candidate as a production profile based only on research ranking.

The report now lists each verified candidate's PID, window title, object address and value history across snapshots. Candidates sharing the same PID and object address are multiple byte flags on one object, not independent chart objects.

## Acceptance

- Confirm the dashboard and menu work as before.
- Run the AutoTrading research flow and confirm the new `VERIFIED CANDIDATE OBJECT IDENTITY AND STATE HISTORY` section appears.
- Confirm ambiguous results do not alter the production profile.
- Confirm MC16 compatibility and Tracker Bridge behavior remain unchanged.
