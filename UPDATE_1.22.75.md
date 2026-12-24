# MCST-Watchdog 1.22.75

Historical timestamp and within-minute accounting fix, including all 1.22.74 fixes.

Position History clocks such as 21.42.51 and 5.58.44 are parsed correctly instead
of being placed at 23:59. The same canonical clock parser now serves entry context
and performance calculations. Dot, colon, ISO T and millisecond forms are supported.

History calculations order closed events and observations at millisecond precision.
The existing source_utc capture time is converted to local time using the Windows
dynamic-timezone API and checked against the stored minute. This prevents a close
from being counted before a preceding open P/L sample in the same minute, or after
a sample which already reflects that close. The chart x axis remains in minutes.
Unverifiable old capture timestamps retain minute precision and are counted as approximate.

Read-only audit of the supplied database (last observation 23 Dec 2026 23:31 local):
- Native December realized: EUR -253.05 and USD -85.73.
- Using stored MC daily EUR/USD rates: realized USD -359.33.
- Latest open P/L USD -44.90; combined USD -404.23.
- Observed combined-curve maximum drawdown: USD -357.62.
These are reported P/L observations, not a certified complete broker-account return.
Open P/L observations begin on 19 December; earlier open history is not reconstructed.

The actual shared C++ history calculator replayed 104 December events and 4,868
stored open/stop observations. The old code classified all 104 timestamped events
as date-only; the new code classifies none as date-only. Historical FX coverage for
this audited account/month was complete in the supplied database.
An independent Decimal calculation confirmed realized and combined totals.

No database rewrite or data deletion. Existing Bridge V199 and corrected USD/EUR
PowerLanguage Host remain compatible. Update Watchdog only.
Validation: 29 C++ portable suites, SQL/JS tests, host/parser harness and 380 source
checks passed. Native Windows/MSVC and live MC acceptance remain required.
