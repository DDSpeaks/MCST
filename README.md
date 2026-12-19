# MCST-Watchdog 1.22.45

Fixes the Open Positions USD-symbol regression with a verified per-broker/account reporting currency. Click P/L currency..., enter USD only when MultiCharts reports that account in USD, and save. This setting persists. Dollar signs are resolved only for that account; explicit EUR/other codes remain unchanged. No FX conversion, rewritten history or guessed instrument terms.

Includes 1.22.44 Closed Trades gray filter-label backgrounds and 1.22.43 collapsible system status. Stop P/L still requires verified instrument currency/point value and a matching current stop. Missing or conflicting stops remain unavailable. For USD stocks, verify USD and point value 1 through Instrument details.

Previously captured EUR history remains EUR. Historical ambiguous dollar rows are not retroactively assigned USD. New collections use the verified currency. The Open Positions realized cards can remain partial/unavailable when stored history lacks usable values.

Source only. Native Windows/MSVC compilation and live visual acceptance remain required. Preserve INI, TradingData and Bridge V195. Build using the existing release workflow; test both tabs and their printing after setting the reporting currency.

---

# MCST-Watchdog 1.22.45

Closed Trades filter labels now share the surrounding gray summary background.

Retains an up/down caret button directly before SYSTEM STATUS. Collapsing keeps the main title/health header and moves every tab/report upward by 350 pixels. Monitoring continues; report selections, tables, printing and log collection stay active. The choice lasts for the current session. No strategy changes.

Source only; native Windows build and visual acceptance remain required. Retains the 1.22.42 Windows UTF-8 conversion build fixes. Keep INI, TradingData and Bridge V195.

Portable checks: python3 Tools/Run-PerformanceValidation.py. Validation log: BUILD_VALIDATION_1.22.45.txt.
