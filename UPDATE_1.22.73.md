# MCST-Watchdog 1.22.73 — reporting currency candidate

- Global EUR/USD reporting selection, persistent and switchable while running.
- Original trade, price and native P/L sample data stay intact.
- Shared reporting conversion across Closed, Open, History, print/export and status reports.
- Current FX uses the existing MC unit-rate service; missing FX remains in source currency.
- Last known current FX can remain visible with a stale marker. Unconverted positions are excluded from target-currency bars/totals.
- Historical daily FX requests and a persistent, additive reporting_fx_v1 table; no substitution of current FX for history.
- Bridge V199: additive commands 59/60, interval request/acknowledgement, monotonically gated Host cycles, atomic ID-bound jobs, bounded queue and matching dated completion.
- Host refresh request follows [Dashboard] refresh_seconds, including the user's five-second setting.
- The existing [Heartbeat] email setting is separate from Host liveness.

Read TESTI_1.22.73.txt. Native Windows compilation and live MultiCharts/PowerLanguage acceptance are still required.
Supported reporting currencies: EUR and USD. Actual MC quote timestamps are unavailable; converted values are daily-rate estimates.
Current report policies use minor units and round converted rows before summation; other rounding conventions may differ by cents.

Technical reference: MultiCharts PMM keyword reference documents convert_currency(datetime, source, target, amount):
https://www.multicharts.com/trading-software/index.php?title=PMM_Keywords
The actual installed MC17 build, currency data source and requested historical dates must be tested before production use.
