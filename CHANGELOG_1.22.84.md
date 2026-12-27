# 1.22.84 (2026-12-26)
- Add one read-only PowerLanguage telemetry signal for chart metadata, AutoTrading state and explicitly selected account/open position snapshots.
- Add an isolated, local-only Watchdog telemetry window with freshness, process identity, duplicate and explicit test roster checks, automatic refresh, bounded viewer-session transition history and local report export.
- Add bounded snapshot transport via Bridge V205; old Bridge Host/Protocol V2 preserved. No new private MC methods or production profile approval.
- Retain previous reporting/monitoring paths; research does not affect production count, broker orders, balances, stop-loss, P/L or alerts.
- Include offline historical Orders/Logs export inspector. No automated live data from these files.
