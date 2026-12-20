# MCST-Watchdog 1.22.40 — period clarity and MLRS live stop logs

Source-only candidate based on 1.22.39. No strategy source code, strategy helper or existing log is modified. Bridge V195 / Protocol V2 are unchanged.

## Why the two Closed Trades figures differ

The supplied screenshot's current-month card shows -253.05 EUR through 19 December, while the selected chart/table range ends on 17 December and shows -228.73 EUR. Those are different periods; the difference is -24.32 EUR. The source confirms this scope difference. The user's database was not available to independently identify the individual 18/19 December rows. Both results are partial as indicated by asterisks; the change does not invent missing amounts or force two different periods to agree.

The current-card date and chart/table date ranges are now explicit. The monthly card is labelled MTD to YYYY-MM-DD. Existing chosen filters and P/L arithmetic are preserved. To compare the same scope, change To to the desired current day and Refresh / Calculate.

## MLRS log fallback

Open Positions adds **MLRS logs...** and a **Stop price** table column. Native MC Orders data keeps priority. When Orders cannot be read, or no matching active closing stop is found, the optional MLRS reader can show the latest matching strategy log level. Confirmed native partial/ambiguous protection is not silently replaced.

Enable the feature in MLRS logs..., select the folder (default C:\MCExtras\StrategyLogs\), the exact MC profile, an optional log-broker alias and an age limit. Only LIVE_ / _LIVE_ TradesAndStops CSV files are considered. No files are changed. CSV header names map fields independently of column order, including V5 SL, BrokerName and AccountNumber aliases, repeated headers, decimal comma and quoted fields. UTF-8/UTF-16LE are supported. Live file changes, incomplete trailing writes, malformed/unknown schemas, stale or conflicting records withhold fallback values.

Rows must match broker mapping, exact account, symbol (only the documented interval prefix is removed), quantity, entry price, trade identity and direction. Closed trades cannot supply a current stop. Multiple matching active trade identities are withheld. Stop timestamps and filenames remain in the protection/source text.

### Known V5 BACKTEST-origin bug

A real live trade can have TradeOrigin=BACKTEST in the current strategy logs. Watchdog does not globally reinterpret BACKTEST rows. In **Confirmed V5 origin-bug TradeIDs**, list only TradeIDs independently confirmed as actual live trades, separated by |. This permits exactly those V5 trade identities from a LIVE-named file to be matched against the current MC position. For a confirmed identity missing its log direction, the actual native position direction is used only after matching account/symbol/quantity/entry. Explicit backtest execution-mode records and backtest files remain excluded. Nothing is relabelled in the strategy or its files.

The supplied IONQ file was replayed locally: seven V5 events yield the latest stop **35.98 USD**, matched to quantity 14 and entry 32.47 after the exact TradeID confirmation. The old stop-event rows omit EntryDateTime; the reader carries it forward only within the same RunID/TradeID from POSITION_OPEN. It also checks the confirmed trade's documented log decimal separator when a native three-decimal entry display is otherwise ambiguous.

An optional example section with this user-confirmed IONQ TradeID is in Examples/StrategyStopLogs_IONQ_Confirmed.example.txt. Merge only that section into the existing INI, or use the dialog. Never overwrite the entire INI with this example. Other BACKTEST-labelled trades need their own confirmations; no global bypass is added.

### Stop price versus stop P/L

The stop price is displayed even if no valid monetary aggregate can be calculated. **USD prices are never treated as EUR.** A verified instrument point value and matching price/P&L currency are still required for stop P/L aggregation. In the supplied screen open P/L is EUR but the IONQ log stop is USD, so the USD stop price can be shown while the EUR stop P/L remains Unavailable. This release does not guess an FX rate. Same-currency valid log results enter the stop scenario with a visible log estimate marker, never a claim of broker confirmation.

## Preference warning fix

The supplied screenshots also show preference-save failures. Performance preference functions incorrectly treated the return value of the INI cache-flush call as a failed write; Windows can return zero for a cache flush. Actual per-key write results now determine success. Real failed writes still report failure. This is limited to performance/instrument/log preferences.

Primary API reference: https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-writeprivateprofilestringw

## Build and update

Open MCST.sln in Visual Studio 2022 and rebuild Release / x64 (or the matching existing ReleaseDeveloper / x64 configuration). Run Tools\Validate-Release.ps1. Keep the existing INI, TradingData, compatibility profiles and Bridge V195. No executable is included. Native Windows compilation, live broker reconciliation and visual/DPI testing remain required.

Run python3 Tools/Run-PerformanceValidation.py for the portable policy, file/collector/panel, COM substitute, SQLite and preview checks. See BUILD_VALIDATION_1.22.40.txt. The interactive HTML contains fictional data and a labelled sample fallback toggle; it does not read local strategy logs.
