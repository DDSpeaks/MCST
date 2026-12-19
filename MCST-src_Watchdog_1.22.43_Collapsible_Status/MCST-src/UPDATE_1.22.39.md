# MCST-Watchdog 1.22.39 — Closed Trades and Open Positions

Source-only candidate based on 1.22.38. The two report tabs are now **Closed Trades** and **Open Positions**. Open Positions is available to every user in the normal and Developer editions, without MLRS code, logs or strategy dependencies. No EXE is included; native Windows compilation and live acceptance are still required.

## Shared presentation

Both views use a slightly darker cool-gray upper summary region, lighter numerical cards, navy headings and full-width etched gray dividers. The tabs remain below System Status, with whitespace above and the existing attached groove below. Closed Trades retains the yearly monthly chart, signed green/red labels, month drill-down, Entry value, Long/Short metadata, Show all rows and diagnostic-report return.

Both report tabs can use the enlarged main window. Switching between them retains the ordinary-window baseline; returning to Activity, Emails or Developer Tools restores that baseline. Closing on a report saves the ordinary startup placement.

## Open Positions

- Exact broker/account/currency scope, remembered with the snapshot-history period and custom dates.
- Four summary cards: today's stored reported realized P/L, this month's stored reported realized P/L, current open P/L and reported month + current open P/L. Today's figure is already part of the month and is not added again. Unknown history stays unavailable.
- Horizontal current/stop-result totals, plus paired solid/hatched per-position bars with signed green/red labels. The bars page in groups of six; totals and the detail table include the full selected scope, not just the visible bars.
- Native scrollable position details: instrument, Long/Short, quantity, average entry, open P/L, conditional stop P/L and protection/data status. Known stop quantities/prices appear in the status column.
- Partial or ambiguous stop coverage remains visible. A partial sum is marked with an asterisk; the room-to-stops figure requires complete current and stop sums.
- Persisted minute snapshots and a Today / Month to date / Custom history selector. Navy = reported realized month-to-date; green = reported realized month-to-date plus open P/L, both as known at capture time. The period selector changes the visible sample range, not those definitions. Monthly resets and data gaps are not joined. Samples are reduced by time bucket for drawing across the entire selected range.

The main report remains vertically scrollable when the monitor cannot fit its full height. Scope, date settings, instrument terms and existing database records persist across restarts. Data collection continues on the existing refresh worker; the panel redraws from collected data every five seconds when visible. Refresh reloads the latest collected snapshot and stored history.

## Data availability and first-use setup

Open positions use the existing verified Tracker read. Provisional UIA fallback and isolated-trial position data are excluded. The new Orders reader is independent read-only UI Automation, in the same MultiCharts process. It never clicks tabs, submits/cancels orders or writes process memory. Bridge V195 and Protocol V2 are unchanged.

**Actual Orders accessibility has not yet been verified on the user's MC 17 installation.** MultiCharts custom grids may not expose UIA Grid/Table patterns. In that case current open P/L can still work, but stop results explicitly remain unavailable; this package does not claim universal broker/build support. The next live test establishes whether this reader is usable on that installation.

1. Keep the existing verified Accounts/Open Positions/History setup working.
2. In the same MC instance, expose one Orders grid and show all active orders in scope. The required English column headers are Profile, Account, Instrument, Action, Order Category (or Category), State (or Status), Quantity Left, Stop, Broker Order ID and OCO ID. Columns may be reordered and extra columns may remain visible. OCO cells may be blank. Avoid filters hiding active orders or displaying only part of a protective group.
3. Open Watchdog's Open Positions tab and choose the exact account/currency series. It shows missing/unreadable data rather than assuming zero protection.
4. Select a position row and click **Instrument details...**. Verify the price/P&L currency and the value of one whole price point per unit/contract from MC Instrument Settings. Stocks normally use 1; futures require their contract point value. These values are not present in the existing verified snapshot, so no asset-class multiplier is silently assumed. The terms are saved for the exact broker/account/instrument. Both price and P/L must use that currency; no FX conversion is applied. A verified currency can disambiguate a bare numeric open P/L, but conflicting explicit currencies remain unavailable.
5. Allow the next normal refresh and compare every stop price/quantity/result to MC before relying on the display. English state/category/action labels are supported initially. Unsupported locales, ambiguous decimal formats or unsupported grids stay unavailable.

The adapter requires two identical complete grid reads, bounded row/column counts and one unambiguous visible grid. Cancelled, rejected, filled and expired orders are excluded. Unconfirmed states, partial/excess quantity, conflicting order versions, duplicate position keys, missing order identity, multiple stop alternatives in an OCO group and stop-limit orders withhold the affected stop scenario. Identical duplicate broker-order rows are counted once. Several independent stop levels covering the exact quantity are supported. Long sell stops and Short buy-to-cover stops use opposite P/L signs.

## Meaning of the figures

Stop P/L is a conditional scenario at the displayed stop price, before costs. It is not a guaranteed exit or assured profit. Instrument point value and matching currencies are required. Broker fills can differ from stop prices.

Reported realized amounts retain the earlier Position History semantics. History coverage, event semantics and commissions have not been independently certified; these are not guaranteed net profit. The headings' asterisks and explanatory text identify this. Missing history is unavailable, rather than a synthetic zero. Account equity/balance changes are not substituted for trading P/L. Closed Trades calculations and contributing-event selection remain unchanged.

Snapshot history starts with this version's collection. Earlier intraday open P/L/stop scenarios cannot be reconstructed from current positions. Corrections to History or instrument terms affect subsequent snapshots; saved curves are what was known at capture time. Local machine time labels the snapshots; switching machine time zones changes that basis.

## Build and update

Open MCST.sln in Visual Studio 2022 and rebuild Release / x64 (or the matching existing ReleaseDeveloper / x64 configuration). Run Tools\Validate-Release.ps1 before packaging binaries. Keep the existing INI, TradingData, compatibility profiles and Bridge V195. The database migration only adds performance_samples and preserves earlier tables; older versions ignore the new table.

See Docs/TESTING_1.22.39.md and BUILD_VALIDATION_1.22.39.txt. The offline HTML companion uses fictional data and browser settings, independently of native INI/database state.
