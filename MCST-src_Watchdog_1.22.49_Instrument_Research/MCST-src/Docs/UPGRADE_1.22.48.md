# MCST-Watchdog 1.22.48 automatic Bridge candidate

## What runs without financial input

A bare dollar sign is interpreted as USD by default, per the user's instruction. Explicit CAD, AUD, EUR or other three-letter codes take priority. Qualified symbols such as C$ are not silently changed. The rule is visible in the report and print output. This is a declared default, not proof that MultiCharts always distinguishes other dollar currencies. Original snapshot text is retained; no historical currency migration is performed.

The existing DD_MCTrackerBridgeHost indicator publishes its own chart's GetSymbolName, GetExchangeName, Category, CurrencyCodeToStr(SymbolCurrencyCode) and BigPointValue on last-bar callbacks. It requests recalculation after five seconds. This reads the actual point value, including non-unit futures multipliers; it does not guess one for all instruments.

Watchdog automatically queues USD-to-EUR and EUR-to-USD unit conversions to Bridge V196. PL consumes one request on a callback, calls convert_currency using ComputerDateTime, and returns the result through the DLL. The pipe worker does not call PowerLanguage or wait for its callback. No manual test switch, ISO code or numeric parameter is required for these supported paths. Initial rates may appear on the next Watchdog snapshot after the callback.

Open stop estimates can use a returned conversion factor when price and reported P/L currencies differ. Native Orders and existing MLRS fallback retain their matching/coverage checks. Existing manual per-instrument values remain optional overrides.

## Important coverage limit

One indicator on SPY supplies SPY metadata only. It does NOT supply IONQ, MGNI or SATL metadata, and this package does not automatically add indicators to other charts or inspect undocumented instrument memory. Without fresh matching metadata or an existing explicit override, those stop calculations remain unavailable. Therefore the original goal of zero-input setup for every position from one host chart is NOT fully achieved. An all-instrument metadata provider remains to be verified and integrated.

The current native reporting/display currency setting is not read. A $ row now uses the approved USD default; explicit currency-coded rows keep their currency. The existing per-currency series remain separate. This does not add a freely selectable unified display currency or convert historical realized results.

## Version and compatibility

Rebuild Watchdog and MCST-TrackerBridge.dll together. Internal Bridge build is V196. Product version remains 1.0; the wire header remains Protocol V2. Additive command 56 (QueueCurrencyRate, payload USD<TAB>EUR or EUR<TAB>USD) and optional AUTO_TERM/AUTO_FX records carry new data. Older bridges still supply base reports, without automatic metadata or rates. Older parsers ignore the optional records. A new host requires V196 exports; do not pair it with an older DLL.

AUTO_TERM fields: symbol, exchange, category, currency, point value, sender age milliseconds.
AUTO_FX fields: source, target, unit rate, requested PL datetime, sender age milliseconds.

Rate requests are limited to two distinct directed pairs. Requests deduplicate, retry after a 30-second timeout, refresh after 60 seconds, and expire from use after 120 seconds. Metadata also expires after 120 seconds. Sender age is preserved by the consumer. These limits measure retrieval age, not FX quote freshness. The MC service may use the previous FOREX session's close; the actual FX quote timestamp is unavailable. Converted stop results are explicitly estimates before transaction costs and assumed stop fills.

## Installation and acceptance

1. Retain the current package, DLL and indicator source. Use an isolated MC test instance with no live strategies for this first trial.
2. In Windows/Visual Studio 2022 rebuild Release|x64. Run Tools/Validate-Release.ps1 and the existing logic tests. This source package contains no rebuilt binaries. Windows/MSVC and MultiCharts/PowerLanguage are not available in the creation environment, so their checks are pending.
3. Stop the isolated MC instance before replacing its DLL at C:\MCExtras\MCST-TrackerBridge.dll. Do not overwrite a DLL used by a running trading instance.
4. Copy MCST.TrackerBridgeHost/PowerLanguage/MCST_Tracker_Bridge_Host.txt into the same existing DD_MCTrackerBridgeHost indicator and compile it. No input values or extra indicator are needed. Regular-chart support for SymbolCurrencyCode/convert_currency is NOT yet confirmed: compiler/runtime errors are acceptance results, not evidence to bypass the restriction. On failure restore MCST_Tracker_Bridge_Host_Stable_Backup.txt and the old DLL.
5. Start the rebuilt Watchdog. Confirm Bridge V196, the current report scope, and automatic instrument/rate counts in the Open Positions status and Tracker snapshot diagnostic. A $ scope should become USD without using P/L currency...; EUR, CAD and AUD must remain separate.
6. Confirm the host chart's own symbol and actual point value in the raw snapshot. For a position in that symbol, verify its stop result against MC. With a USD-priced position and explicitly EUR-reported P/L, confirm the FX estimate label and compare the result. Unrelated symbols must remain unpopulated, rather than inheriting the host's terms.
7. Pause/remove the host in the isolated test. Confirm automatic metadata/rates expire. A changed exchange, expired request or unsupported currency pair must not silently produce a total.

No strategy code, orders, stops, broker settings or live deployment were changed by preparing this package.

## Validation performed

Portable performance/policy tests and source/package checks pass. The actual new host queue/cache exports and the actual snapshot parser were separately compiled/exercised with small Win32 substitutes. This verifies algorithms and source wiring, not Windows ABI, PowerLanguage keyword availability, a real currency-service response, or full all-instrument coverage.

## Primary documentation consulted

https://www.multicharts.com/trading-software/index.php?title=BigPointValue
https://www.multicharts.com/trading-software/index.php?title=Category
https://www.multicharts.com/trading-software/index.php?title=PMM_Keywords
https://www.multicharts.com/trading-software/index.php?title=ComputerDateTime
