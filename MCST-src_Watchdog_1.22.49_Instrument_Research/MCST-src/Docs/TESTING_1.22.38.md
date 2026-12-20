# Tab divider and monthly P/L label tests

From the source root:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I MCST.Tests/Win32ValidationMocks MCST.Tests/HistoryTabsLayoutTests.cpp MCST.Watchdog/DashboardLayout.cpp -o /tmp/mcst-tabs38
/tmp/mcst-tabs38
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I MCST.Tests/Win32ValidationMocks MCST.Tests/TradingPerformanceHarness.cpp MCST.Watchdog/TrackerDateParser.cpp -o /tmp/mcst-month38
/tmp/mcst-month38
node MCST.Tests/PerformancePreviewTests.js
python3 Tools/Validate-Source.py
```

The layout test executes the production layout and groove painter with Win32 substitutes across 96/120/144/192 DPI and 920/1280/1920 widths. It verifies the upper gap, exact tab/divider attachment, content bounds, scaled thickness and four paint bands inside the divider bounds.

The monthly component harness executes production chart code and checks the signed green profit and red loss labels, plus existing collection, report navigation and fit/preferences behavior. GDI text records use the active text color and restore the preceding color. The HTML test checks signed green/red/zero labels and divider markup/styles in addition to existing interaction tests; DOM is substituted.

Native Windows/MSVC Release x64, actual GDI rendering, RDP/DPI interaction and HTML browser pixel checks remain required. See UPDATE_1.22.38.md for acceptance steps.
