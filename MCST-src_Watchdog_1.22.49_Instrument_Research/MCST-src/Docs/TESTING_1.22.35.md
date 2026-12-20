# All-row layout and persistence tests

From the source root:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I MCST.Tests/Win32ValidationMocks MCST.Tests/TradingPerformanceHarness.cpp MCST.Watchdog/TrackerDateParser.cpp -o /tmp/mcst-month35
/tmp/mcst-month35
node MCST.Tests/PerformancePreviewTests.js
python3 Tools/Validate-Source.py
```

The component test uses actual production handlers with substituted Win32/GDI/profile/SQLite dispatch. It verifies compact/expanded sizes, checkbox persistence, 30 and 300 rows, main-window growth and monitor bounds, access to the report bottom, Full report behavior, unfinished-date independence, restart restoration, 125% DPI, maximized-window behavior and extreme row-count limits. The expanded-geometry component suite also passed AddressSanitizer/UndefinedBehaviorSanitizer (leak detection disabled). The offline companion uses a DOM substitute. Native Windows/MSVC build, Tools/Validate-Release.ps1 and real visual checks remain required.
