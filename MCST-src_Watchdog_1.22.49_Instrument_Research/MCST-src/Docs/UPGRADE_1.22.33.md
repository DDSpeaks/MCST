# MCST-Watchdog 1.22.33 — entry value next to result

This version adds Entry value immediately before Result and removes the misleading Side column from the month event table. It displays the stock position's absolute quantity multiplied by its reported average entry price. The same value is included in the month text export. Side is removed from this concise table and its month export: the stored History Position field may be Flat, which does not establish the original trade direction. No direction is guessed or reconstructed from P/L. The table now shows Time, Instrument, Quantity, Entry value and Result. Raw broker position status remains available only in the existing full diagnostic report. Existing event filtering, P/L totals, chart, saved selections and collection remain unchanged.

The existing stored History quantity and price fields are used; no Bridge update, database migration or new data capture is required. MultiCharts documents the Positions History Average Price column as the average executed entry price:
https://www.multicharts.com/trading-software/index.php?title=Order_and_Position_Tracker#Positions_History_Tab

Calculation uses exact decimal arithmetic and rounds only the final value to two decimals. A negative short quantity gives a positive entry value. An explicit price currency/symbol is retained. If the stored price has no currency, the value is marked (native); the separate P/L currency is never assumed to be the price currency. Missing, zero, ambiguous or invalid inputs and numeric overflow display Unavailable. No entry price is reconstructed from exit prices, other rows or realized P/L. The formula is the requested stock quantity times price; no contract multiplier or FX conversion is applied.

## Build and update

Source-only candidate based on 1.22.32. Open MCST.sln in Visual Studio 2022 and rebuild Release / x64 (or the matching existing ReleaseDeveloper / x64 build). Run Tools\Validate-Release.ps1 and verify the new column on your Windows system. No compiled EXE is included; the preparation environment cannot run Windows/MSVC or native GDI rendering checks.

Keep the existing Bridge V195, compatibility profile, INI files and TradingData. After building and checking Windows output, update only the matching Watchdog executable. Existing historical rows can show the new value immediately when their stored quantity and average entry price are valid.

## Interactive companion

Open Preview/MCST_Watchdog_1.22.33_Preview.html in a browser. The example November 2026 AAPL row has 100 shares at an entry price of USD 25, so Entry value is USD 2,500 next to its unchanged USD 325 result. All data is fictional; this is a companion prototype, not a native Windows screenshot. Browser preferences are separate from the application's INI.

## Validation

Entry-value tests cover positive/negative/fractional quantities, price precision, final half-cent rounding, decimal comma/dot/grouping, explicit and unknown currency, invalid/ambiguous inputs and overflow. The production monthly component harness verifies the new column, removal of Side/Flat from the table export, and unchanged month result/reconciliation. The offline companion JavaScript test checks its entry values with a DOM substitute. Existing chart/model, real SQLite and source/package checks are retained. Native Windows build/visual tests and Tools\Validate-Release.ps1 remain to be run.
