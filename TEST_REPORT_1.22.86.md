# Watchdog 1.22.86 / V207 — test report
27 December 2026

## Source and implementation
- SHA256 of input 1.22.85 archive verified against supplied checksum.
- The previous real MC validation was passive only; no new native getter runtime evidence was available.
- Added user-initiated two-phase queues via actual Watchdog wizard and existing bounded Bridge state machine; no changes to production trading/stop logic.
- Actual-source UI harness covers both complete queues, order of every request, required V207, stop on a rejected or unrelated response, review boundary, and unavailable commit.
- Actual-source Bridge harness tests sparse slot indices, mapped count markers, invalid provider instance blocking before getter, and non-commit of mapped trials; existing simulated legacy validation preserved.
- Passive report harness covers exact in-module provider and off-module/mismatched method rejection.
- First portable run found a test-fixture error: the mock image size was left zero by an earlier negative test; corrected the fixture and reran. No weakening of production checks.
- Targeted current-source harnesses and 451 package/source checks passed. Full portable regression runner passed on rerun, including 41 C++ suites, SQLite, JavaScript, and additional native-source mocked harnesses. The subsequently touched UI/Bridge harnesses were rerun successfully. Output: VALIDATION_1.22.86_PORTABLE.log.

## Not verified here
- Windows/MSVC Release x64 compilation, PowerShell on Windows, integration on actual MC 17.0.30625.400.
- Whether native getter works safely on current MC, actual row counts/headers, index zero semantics, complete active Orders/stop coverage, Charting controlled transitions, restart and multi-process validations.
- No new production authorization, no production deployment or GitHub push.
- The native private getter may hang/crash even with structural gates. Test only in isolated paper MC.

Deliverable is source only. Follow TESTI_1.22.86.txt.
