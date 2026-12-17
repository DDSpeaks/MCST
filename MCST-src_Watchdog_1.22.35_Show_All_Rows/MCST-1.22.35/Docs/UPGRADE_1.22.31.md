# MCST-Watchdog 1.22.31 — monthly account chart and event drill-down

Add a native Win32/GDI monthly reported P/L bar chart inside Trading Performance. Choose a broker/profile-account-currency series; account numbers reused across brokers and different currencies remain separate. Positive bars are green, losses red, actual calculated zero blue; unavailable data grey, excluded amounts marked *, overflow withheld. Missing months are represented explicitly and never inferred as zero. Exact integer hundredths use the existing money policy.

Click a month column to display its cached account events below, including timestamp, symbol, side, quantity, price, original P/L and INCLUDED/EXCLUDED treatment. Other currencies are shown for context but excluded from the selected bar; included rows reconcile exactly to the bar. Full report restores the existing report and account snapshots. Save current view... exports the displayed drill rather than refreshing away from it. Dirty filters are flagged; clicks remain bound to the chart's immutable query snapshot until Refresh / Calculate.

Twelve-month paging defaults to the most recent page. A common Y-axis across the selected series/range supports comparison between pages. Chart ranges are bounded to 240 months with an explicit message; longer text reports remain available. Resizing recomputes geometry and hit testing. Adaptive initial window sizing uses the desktop work area. SQL History queries bind date/account/profile filters instead of loading all stored history.

A non-destructive History day/timestamp index is added if missing; existing tables and records are retained.

No Bridge change: retain V195 and the existing four-page profile. Update the Watchdog EXE in the same deployment directory and preserve INI/TradingData. No new MC learning required. Open Trading Performance, select dates/filters, Refresh / Calculate, choose Chart series, then click a column. The chart is stored reported P/L, not verified net profit or a reconstructed account balance; MC history coverage, costs and event semantics remain provisional.

Validated: 307 source/package checks; pure chart/model/geometry/hit/drill tests; actual monthly/report/paint/click/selector/paging/export event code through Windows/GDI/SQLite dispatch mocks; real SQLite parameterized filter/injection tests; existing Tracker UI component harness. Chart model and extended monthly harness passed ASan/UBSan with leak detection disabled. No native Windows/MSVC build or real GDI rendering check. Source package only.

