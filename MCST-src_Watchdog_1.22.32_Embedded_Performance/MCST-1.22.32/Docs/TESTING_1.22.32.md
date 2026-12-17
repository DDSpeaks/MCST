# Performance view validation

From the source root, using GCC and Node.js:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic MCST.Tests/MonthlyChartPolicyTests.cpp -o /tmp/mcst-chart-tests
/tmp/mcst-chart-tests
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I MCST.Tests/Win32ValidationMocks MCST.Tests/TradingPerformanceHarness.cpp MCST.Watchdog/TrackerDateParser.cpp -o /tmp/mcst-month-component
/tmp/mcst-month-component
g++ -std=c++17 -Wall -Wextra -Werror -pedantic MCST.Tests/TradingPerformancePolicyTests.cpp MCST.Watchdog/TrackerDateParser.cpp -o /tmp/mcst-money-tests
/tmp/mcst-money-tests
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -pthread -I MCST.Tests/Win32ValidationMocks MCST.Tests/TrackerValidationUiHarness.cpp -o /tmp/mcst-tracker-ui
/tmp/mcst-tracker-ui
python3 MCST.Tests/TradingPerformanceSqlTests.py
python3 Tools/Validate-Source.py
node MCST.Tests/PerformancePreviewTests.js
```

The component harness executes production collection, report, chart paint/click, virtual table, sorting, scrolling and preference load/save functions. Windows/GDI/profile calls and SQLite function dispatch are substituted. The separate SQL test executes the production SQL against real SQLite. The HTML companion test executes its actual JavaScript with substituted DOM elements. These are not Windows binary or pixel-rendering tests. AddressSanitizer/UndefinedBehaviorSanitizer also passed for the monthly component (leak detection disabled).

Tools/Validate-Release.ps1 and native Windows/MSVC Release x64 build/runtime checks remain required. See the acceptance steps in UPGRADE_1.22.32.md.
