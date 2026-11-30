# Standalone tests and Windows follow-up

Use the previous release's test commands, with the current source root and four-page expectations. Additional tests:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic MCST.Tests/TradingPerformancePolicyTests.cpp MCST.Watchdog/TrackerDateParser.cpp -o /tmp/mcst-month-policy
/tmp/mcst-month-policy
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I MCST.Tests/Win32ValidationMocks MCST.Tests/TradingPerformanceHarness.cpp MCST.Watchdog/TrackerDateParser.cpp -o /tmp/mcst-month-component
/tmp/mcst-month-component
python3 MCST.Tests/TradingPerformanceSqlTests.py
python3 Tools/Validate-Source.py
```

The SQLite SQL test executes production statement strings against Python's real SQLite. The C++ component test exercises actual collection/report code through dispatch mocks. Neither proves the Windows winsqlite3 ABI or native MC behavior.

Windows checklist: MSBuild Release x64; logic tests and Validate-Release.ps1; preserve existing INI/TradingData; validate four distinct pages in the real MC Tracker; save and restart; verify History in normal snapshots; open Trading Performance and test date/account/profile filters, first/latest snapshots and Save report...; restart and confirm persistent data. Test with the MC History date filter deliberately empty, then populated; missing data must not appear as zero. Confirm no warnings for normal extra MC helper processes and unchanged AutoTrading counts.
