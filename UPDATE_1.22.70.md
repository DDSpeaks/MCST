# MCST-Watchdog 1.22.70

Includes all corrections from 1.22.69 (current account summaries and Windows decimal separator).

Currency token recognition now has one implementation: `MCST.Shared/CurrencyPolicy.h`, `ExtractReportedCurrency`. Reported money and entry-price parsers delegate to it. Open Positions, Closed Positions, monthly charts, Performance History, trade context, account discovery, text/HTML status reports and alert/heartbeat email generation use that same recognition policy. Print/PDF reports reuse the resulting calculated amounts.

Rules:

| Reported text | Currency |
| --- | --- |
| $ 500 / 500 $ | USD |
| euro sign 500 / 500 euro sign | EUR |
| USD $ 500 | USD |
| CAD $ 500 / AUD $ 500 | CAD / AUD |
| EUR with euro sign | EUR |
| USD with euro sign / mixed dollar and euro signs | Invalid; not summed |

Explicit ISO codes take priority over a dollar symbol; choosing a display/account currency cannot relabel a reported amount. No FX conversion is introduced. USD and EUR totals stay separate.

`ParseReportedMoney` remains the common cents parser. `NormalizeReportedCurrencySymbols` uses the common parser and changes only recognized currency symbols in calculation/report copies, retaining the original numeric spelling. The old `ResolveReportedDollar` name is a compatibility alias with no independent recognition rules. Entry prices use the same currency token extractor with their existing higher-precision numeric parser.

Original Tracker snapshots and database history identities are not changed. Ticker names, logs and other non-money fields are not normalized. Status report account money and open/history P/L fields show ISO codes when symbols are recognized. Generated totals retain the Windows user's decimal separator. Parenthesized money is correctly negative, including HTML loss coloring.

Tests exercise raw dollar/euro values through every amount calculation path, explicit CAD/AUD codes, dot/comma conventions, parentheses, conflicting symbols, open and current-month status totals, report/HTML/alert output, and preservation of original snapshots and MC price decimals. Existing native logic test expectations now follow the Windows decimal separator and expect bare-dollar rows to be included.

Source package only. Native Windows/MSVC build and live MC/email acceptance remain required; no messages were sent or software installed during testing.
