# Test report — Watchdog 1.22.84 / Bridge V205, 26 December 2026

**Release candidate / research only.** No native Windows executable/DLL produced in this environment.

## Evidence and implementation
- Earlier PL1 actual MultiCharts paper test: account probe compiled as a Signal, found the explicitly selected account, correct flat position count; chart AutoTrading OFF→ON→OFF read correctly as Signal including timer updates. Nonempty positions and actual broker balance values not verified.
- Combined Signal uses documented PL account/position and instrument/AutoTrading functions, same chart timer method demonstrated by PL1, plus additive V205 MCBridge_PL_Frame. One chart can also be the account reporter. All account numbers omitted, numeric results raw.
- Atomic process-scoped chart/account snapshots in C:\MCExtras\PLTelemetryTest. PID + process creation time + uptime stamp + app ID + unique user label. Bounded staged account transaction; invalid/partial/stale results cannot be interpreted as production fact.
- Local-only telemetry window auto-refreshes, displays chart/position details, configured-roster coverage, unknown/missing/conflicting states, and a bounded viewer-session observation log; local report export.
- No changes to order routing, strategy logic, production account/position/AutoTrading aggregation, P/L/ECB or alert paths. No new compatibility approval. Historical Orders/Logs export inspector is offline and separate. Actual active orders, stop coverage, closed position history and event log remain UNKNOWN for unsupported Tracker build.

## Portable validation
- **40 C++ suites PASSED** in the portable runner, including three new suites for telemetry schema/freshness/coverage, the actual writer with Win32 substitutes, and the actual viewer with Win32 substitutes.
- Existing SQL/JavaScript validations and actual-source host/Tracker/AutoTrading harnesses passed.
- **438 source/package checks passed**, including production separation and packaging.
- Offline historical export inspector self-test passed (encoding, duplicate rows, ID handling, locale, strict schema and research-only result).
- Final post-review reruns of new suites and static checks passed.
- See VALIDATION_1.22.84_PORTABLE.log.

## Not verified here
- Native Windows/MSVC Release x64 compile and actual exported ABI.
- Combined PowerLanguage Signal compilation and real V205 DLL calls on MC17, simultaneous charts, open paper positions, restart and stale reporting.
- Larger-scale deployment, write/read latency, process isolation, native integration or live acceptance. Windows-only writer and view tested using mocks, not actual Windows.
- No signed binaries, no GitHub push, no external communications.
- Follow the one integrated TESTI_1.22.84.txt on an isolated paper environment. Do not copy the V205 DLL into a live MC process or change a production strategy.
