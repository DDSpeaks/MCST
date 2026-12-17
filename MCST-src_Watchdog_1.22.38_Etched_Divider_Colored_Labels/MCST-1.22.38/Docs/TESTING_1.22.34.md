# History context tests

From the source root:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic MCST.Tests/HistoryTradeContextTests.cpp -o /tmp/mcst-context-tests
/tmp/mcst-context-tests
g++ -std=c++17 -Wall -Wextra -Werror -pedantic MCST.Tests/HistoryTradeReplay.cpp -o /tmp/mcst-history-replay
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I MCST.Tests/Win32ValidationMocks MCST.Tests/TradingPerformanceHarness.cpp MCST.Watchdog/TrackerDateParser.cpp -o /tmp/mcst-month-component34
/tmp/mcst-month-component34
g++ -std=c++17 -Wall -Wextra -Werror -pedantic MCST.Tests/MonthlyChartPolicyTests.cpp -o /tmp/mcst-chart34
/tmp/mcst-chart34
python3 MCST.Tests/TradingPerformanceSqlTests.py
python3 Tools/Validate-Source.py
node MCST.Tests/PerformancePreviewTests.js
```

HistoryTradeReplay accepts UTF-8 TSV on stdin with nine fields: profile, account, ISO day, original timestamp, instrument, position, quantity, average entry price and reported P/L. It prints aggregate counts only. The supplied personal exports are not packaged.

Context tests cover long/short closures, signed quantities, native entry values, partial reductions, pre-range metadata, exact broker/account/instrument isolation, repeated Flat rows, contradictory signs, missing chronology, conflicting same-time transitions and decimal evidence. Component tests execute the actual month-table code with substituted Win32/GDI/profile/SQLite dispatch. SQL tests use real SQLite. The HTML companion uses a DOM substitute. These do not replace native Windows/MSVC or visual testing.
