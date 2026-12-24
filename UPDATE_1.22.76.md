# Watchdog 1.22.76 — independent ECB currency service

- Reporting-only EUR/USD. Watchdog downloads reference data directly from the European Central Bank (ECB) over certificate-validated HTTPS. No broker credentials, no MC conversion, and no orders or strategy changes.
- New background thread: daily request on each start followed by full history if missing, otherwise 90-day catch-up; daily-file checks every 30 minutes. Daily and history requests have independent retry schedules and never run simultaneously. Failed requests retry with increasing 1–30 minute delays. No HTTP call on UI or Tracker collection threads.
- New `TradingData/EcbReferenceRates.db` stores published EUR/USD observations and valuation audit (requested day, actual reference day, reciprocal rate, source, UTC fetch and policy). Separate database avoids locking the existing trade database during large inserts. Existing `TradingPerformance.db` and `reporting_fx_v1` history are preserved; the exact previously recorded Legacy MC direction/day takes precedence.
- Historical conversion uses the requested day's actual publication, or last preceding TARGET publication on non-publication days. A missing historical weekday is not substituted with a current rate. Live uses the latest published rate; weekends and TARGET holidays do not imply staleness. A missing expected publication or failed download is explicitly flagged. Cutoff 15:30 UTC is conservative year-round; a same-day reference already received is used immediately. The XML provides the reference date, not the precise publication timestamp.
- If no conversion is available, source currency remains visible and the target subtotal is marked partial. Existing P/L remains visible across Tracker/FX interruptions.
- Stop estimates use the same ECB cache where currencies differ; they remain reporting estimates, not actual broker fills or instructions. Both history charts, cards, prints and status copies retain the shared conversion policy.
- PowerLanguage Host retains only initialization, heartbeat, refresh interval and instrument metadata. Existing DLL V199 protocol commands and historical data parser remain backward compatible but are not used by active reporting FX paths.
- Original production strategy, UTurn, stops/order handling and raw transaction values are not changed.

## Safe installation
1. Keep the currently problematic Host off the live SPY chart. Save the original source, DLL and Watchdog binaries/config. Back up TradingData.
2. Build the VS2022 source solution (Release x64; Developer separately if needed). Do not use the GitHub publishing script until build/tests succeed. The archive contains only source, not a confirmed Windows binary.
3. On an isolated Watchdog/MC configuration using a **copy** of the trade database, test Watchdog without the Host first. Check that ECB cache fills and that existing Legacy MC history agrees with 1.22.75.
4. Only in an isolated/non-live MC instance replace the existing indicator with the metadata-only `MCST_Tracker_Bridge_Host.txt`; compile it. Confirm heartbeat, interval and instrument terms before reintroducing it. No change to strategy charts during live execution.
5. Check Open Positions, Closed Positions, both history graphs, prints and status report with native, EUR and USD settings. Disconnect network, restart from cache, observe source currency if no rate exists. Reconnect and verify recovery.
6. If reverting, restore prior Watchdog binary/settings and keep the prior FX-calling Host disabled; leave the new independent DB in place (old Watchdog ignores it). Do not delete the original TradingPerformance.db.

Source attribution: European Central Bank, EUR reference rates (https://www.ecb.europa.eu/stats/policy_and_exchange_rates/euro_reference_exchange_rates/html/index.en.html). Derived reciprocal rates and reporting totals by Watchdog. Reference data is not a transaction exchange rate.
