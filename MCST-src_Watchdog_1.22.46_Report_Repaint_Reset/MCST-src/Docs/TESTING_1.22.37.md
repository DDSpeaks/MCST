# Report-tab window placement tests

From the source root:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I MCST.Tests/Win32ValidationMocks MCST.Tests/ReportTabWindowPlacementTests.cpp -o /tmp/mcst-report-placement37
/tmp/mcst-report-placement37
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I MCST.Tests/Win32ValidationMocks MCST.Tests/TradingPerformanceHarness.cpp MCST.Watchdog/TrackerDateParser.cpp -o /tmp/mcst-month37
/tmp/mcst-month37
node MCST.Tests/PerformancePreviewTests.js
python3 Tools/Validate-Source.py
```

The window-placement test executes the production helper with Win32 substitutes. It covers capture before growth, report auto-fit/manual resize without overwriting the original, exact return placement, repeated report visits, latest normal-view resize, maximized state and restore rectangle, a negative-coordinate monitor, shutdown baseline access, and capture/restore failure handling. Source checks verify actual tab-change and shutdown wiring in main.cpp. The component suite retains the report-return, background, fit and preference regression checks. Native Windows/MSVC and visual placement tests remain required.
