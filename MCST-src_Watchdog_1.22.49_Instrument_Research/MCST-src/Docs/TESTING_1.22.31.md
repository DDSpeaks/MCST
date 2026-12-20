# Monthly chart tests

From the source root:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic MCST.Tests/MonthlyChartPolicyTests.cpp -o /tmp/mcst-chart-tests
/tmp/mcst-chart-tests
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I MCST.Tests/Win32ValidationMocks MCST.Tests/TradingPerformanceHarness.cpp MCST.Watchdog/TrackerDateParser.cpp -o /tmp/mcst-month-component
/tmp/mcst-month-component
python3 MCST.Tests/TradingPerformanceSqlTests.py
python3 Tools/Validate-Source.py
```

The monthly component executes actual paint/click/selection/paging handlers through GDI/Win32 substitutes; it is not a pixel rendering test. A temporary actual text-file export verifies that the selected drill view is saved, then removes test files. Existing four-page Tracker tests remain available.

Windows follow-up: Release x64 build and Validate-Release.ps1, preserve TradingData/INIs and retain V195/profile; open Trading Performance; select each broker/account/currency, compare bar totals against included month rows; test positive/negative/zero/missing months, excluded amounts, partial-month dates, previous/next page, resize/DPI and selection outline. Edit filters before refresh and ensure clicks stay on the old marked snapshot; refresh and verify new data. Save a month drill, return Full report and save that report. Verify GDI resources remain stable while repainting/resizing. Native Windows rendering has not been exercised here.
