# MCST-Watchdog 1.22.52

Adds robust missing-stop fallback for the corrected V5 live logs. A calculated native stop remains first. When native stop calculation is unavailable, the log can provide an explicitly labelled strategy level, with filename and timestamp. Native diagnostic information is retained. A log is never described as broker-confirmed protection.

V5 LIVE records without a Direction column can use an unambiguous GoLong/GoShort marker from LogTradeReason. A known decimal convention from a matching LIVE trade can disambiguate the native three-decimal entry text. A later stop with a new timestamp clears an earlier same-second price conflict; conflicts at the newest timestamp still block use.

The supplied anonymized regression fixtures reproduce the three corrected logs: IONQ 35.98 USD, MGNI 32.22 USD, SATL 2.79 USD. IONQ/MGNI match the native entry and quantity. SATL has log entry 2.250 vs broker average 2.244. Its price is displayed only as a candidate, marked with that mismatch and excluded from stop P/L. No entry price is rewritten or matching tolerance loosened. Multiple possible trades, closed trades and stale or partial logs retain their exclusion rules.

## Install and use

Build ReleaseDeveloper | x64 (or the normal Release x64 for report use). Existing Bridge V197 remains compatible; there is no Bridge ABI or PowerLanguage change. The research functions from 1.22.51 remain present. No strategy/trading changes are included.

Back up the active logs, then replace only the three corrected IONQ/MGNI/SATL CSV files using TradesAndStops_LIVE_Corrected.zip supplied separately. In Open Positions -> MLRS logs..., keep live-log reading enabled, the correct log folder, and the matching broker/profile. Refresh the report. Do not copy backup/original files into the monitored folder. Preserve account filters and existing settings.

A numeric stop P/L still requires verified instrument currency and point value, or fresh matching automatic metadata. If these are unavailable the stop price can be shown while Stop P/L stays unavailable. This version does not invent a multiplier or resolve QuoteManager's inaccessible UI provider.

## Validation

The actual matching/fallback policy is tested with anonymized corrected log fixtures, including latest levels, native priority, account isolation and the SATL candidate exclusion. Existing portable performance, UI-substitute, native research and source checks pass. Windows/MSVC compilation and live MultiCharts verification are still required; no EXE/DLL binaries are included.
