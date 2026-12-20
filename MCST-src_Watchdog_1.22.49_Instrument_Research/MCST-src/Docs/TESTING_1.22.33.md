# Entry-value validation

From the source root:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic MCST.Tests/EntryValuePolicyTests.cpp -o /tmp/mcst-entry-tests
/tmp/mcst-entry-tests
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I MCST.Tests/Win32ValidationMocks MCST.Tests/TradingPerformanceHarness.cpp MCST.Watchdog/TrackerDateParser.cpp -o /tmp/mcst-month-component33
/tmp/mcst-month-component33
node MCST.Tests/PerformancePreviewTests.js
python3 MCST.Tests/TradingPerformanceSqlTests.py
python3 Tools/Validate-Source.py
```

Existing chart and component test commands remain documented in TESTING_1.22.32.md. Component UI/SQLite dispatch, profile access and DOM calls are substituted; these are not Windows binary or pixel tests. Check Release / x64 on Windows using the update instructions.
