# MCST-Watchdog 1.22.34 — restored trade direction and pre-close entry context

Restores Side in the month table and month export. Columns are Time, Instrument, Side, Quantity, Entry value and Result. Long/Short comes from observed Position History states with a consistent signed quantity. Flat is never presented as a trade direction.

## Evidence and correction

The supplied Order export has 10,086 rows and Action values Buy/Sell, including filled Exit/Buy rows. It has no separate Sell Short or Buy to Cover Action values. Manual orders can be labelled Type=Entry while closing an existing position. Consequently a Buy/Sell or Entry/Exit label alone is insufficient to identify every original position direction.

The supplied History export has 2,408 rows, including 272 explicitly Short rows with negative quantities, and 346 Flat rows. Flat closures have zero quantity and an empty Average Price. Version 1.22.33 could not calculate an entry value directly from those rows. This release fixes that by reconstructing display metadata from the stored pre-close state of the exact same profile, account and instrument.

Chronological replay of the full supplied History file resolved 333 Flat row directions: 312 Long and 21 Short. Thirteen rows were left unavailable because conflicting states share the same timestamp; their order is not guessed. Entry values were available for 327 Flat rows. The supplied files are not included in the source package; only aggregate validation results and anonymized synthetic tests are included.

## Resolution rules

- Sort using the validated ISO day and the original displayed clock; colon/dot clocks and milliseconds are supported.
- Keep profile, account and exact instrument names separate. Do not merge ticker aliases, guess broker identities, or correlate by P/L sign.
- A valid Long state has a positive quantity; a valid Short state has a negative quantity. Contradictions invalidate reconstruction.
- A Flat closure uses the previous observed active state's direction, signed quantity and average entry price. It clears that active state afterwards; a later Flat does not reuse an old trade.
- Identical refresh snapshots update state without becoming new entries. Conflicting same-timestamp states or unparseable clocks do not produce guessed closure metadata.
- For a nonzero-P/L row with a same-direction quantity decrease, use the observed reduction as the closed quantity and the previous average entry price. A nonzero-P/L row without a known reduction keeps direction if explicit, but entry quantity/value remain unavailable.
- For a date-filtered view, load the latest stored day before From per exact position key as context, plus the selected range. Context rows enrich metadata only and never enter the selected P/L sum.
- Derive a decimal-separator hint from unambiguous reported prices within the same profile/account. This permits actual three-decimal prices such as 5,415 while withholding ambiguous formats if evidence conflicts.

Entry value remains a positive stock-size amount, absolute quantity times the observed average entry price, rounded once to cents. Native price currency/units remain separate from the P/L currency. There is no FX conversion or assumed instrument multiplier. Unavailable data displays Unavailable rather than a fabricated side, quantity or entry amount.

The existing provisional monthly P/L calculation and contributing-event selection are unchanged. This is metadata reconstruction from stored broker states, not certification that broker snapshots form a complete fill ledger. Raw broker position status remains in Full report.

## Build and update

Source-only candidate based on 1.22.33. No EXE is included. Open MCST.sln in Visual Studio 2022 and rebuild Release / x64 (or the matching existing ReleaseDeveloper / x64 configuration). Run Tools\Validate-Release.ps1 and verify the view on Windows. The preparation environment cannot run Windows/MSVC or native Windows/GDI visual checks.

Keep the existing Bridge V195, compatibility profile, INI files and TradingData. No Orders native reader or new memory offsets are introduced. A non-destructive history_position_day index is added if missing; no existing table or record is replaced. Update only the matching Watchdog executable after building and checking Windows output.

A previous-position record must exist in the Watchdog database for a Flat closure to acquire metadata. An exported History file can contain older states that were never collected into that database; missing states stay unavailable. No new import step is introduced by this release.

## Test on Windows

1. Open a month containing known long and short closures. Confirm Side is Long/Short, never Flat, and signed quantities agree with the stored prior state.
2. Compare recovered Entry value with the prior Average Price times absolute quantity. Check partial closures, multi-entry periods, repeated snapshots and conflicting same-second changes.
3. Select a month whose position opened in an earlier month. Its pre-range metadata may be used, but the result total must still contain only selected-range P/L rows.
4. Check each broker/account and unchanged result reconciliation. Missing or ambiguous context must stay unavailable.
5. Export the month, then open Full report. Verify saved selections, year paging and other tabs still work.

## Offline companion

Preview/MCST_Watchdog_1.22.34_Preview.html illustrates the restored column using fictional data and signed short quantities. It is not a native Windows screenshot or a live connection. Its JavaScript was tested with substituted DOM elements, not pixel rendering.
