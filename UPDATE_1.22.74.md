# MCST-Watchdog 1.22.74

Month realized + open and historical chart coverage fix.

The 1.22.73 combined summary could omit still-unconverted foreign realized P/L.
When EUR -253.05 was pending and USD realized was -85.73 with USD open -44.90,
it showed only USD -130.63. The new card preserves EUR -253.05 and USD -130.63
as separate components and labels the card FX pending. It becomes a single
reporting-currency total only when the necessary conversions are available.
No current FX is substituted for missing historical daily FX.

The request queue now removes completed/cached and obsolete-target jobs.
Current rates and this month's daily jobs take priority over older chart backfill.
Status also reports the number of cached daily rates for the active target.

Open/Performance History share the same month calculation and partial-FX coverage.
The charts explicitly identify selected-currency subtotals and count historical
samples awaiting FX. Missing converted samples remain gaps, not zeros.
Open Positions now keeps a separate visible legend for purple observed peak and
red drawdown (decline from peak, not position P/L). The diagnostic note no longer
overwrites this legend. Printed charts carry the partial-FX notice too.

Bridge V199 and the previously corrected USD/EUR PowerLanguage Host remain compatible.
Only Watchdog needs rebuilding/updating for this change. Preserve INI and TradingData.

Validation: full portable suite (28 C++ suites, SQL, JS preview, real host/parser harness,
380 source/package checks) passed. The focused regression checks the screenshot
components and equality of the combined card and both monthly chart endpoints.
Windows/MSVC build and the user's actual stored historical observations were not tested.
Native MultiCharts currency-data availability still determines whether rates can be supplied.
