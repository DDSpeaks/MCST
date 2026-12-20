# Diagnostic report rendering and return tests

From the source root:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I MCST.Tests/Win32ValidationMocks MCST.Tests/TradingPerformanceHarness.cpp MCST.Watchdog/TrackerDateParser.cpp -o /tmp/mcst-month36
/tmp/mcst-month36
node MCST.Tests/PerformancePreviewTests.js
python3 Tools/Validate-Source.py
```

The component test executes the production report paint-color handler repeatedly from an initially transparent/incorrect-color context and verifies the opaque matching background/brush while ordinary labels retain their drawing mode. It checks toolbar labels, the dedicated return button, focus restoration, repeated round trips, unchanged selected month/series/rows/sorting and the retained expansion option. Existing collection, export, context and fit tests remain in the harness. Win32/GDI/profile/SQLite dispatch is substituted: this is not a native scrollbar pixel test.

The offline companion test also checks the explicit return route. Native Windows/MSVC build, Tools/Validate-Release.ps1 and real scrolling/repaint tests remain required; follow UPGRADE_1.22.36.md.
