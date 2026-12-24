# 1.22.78 — Stop evidence research
Read-only research on existing refresh worker, all retained positions and visible Orders, independent of selected account. UTF-8 transition snapshots in C:\MCExtras\StopLossResearch.tsv, 8 MiB rotation retaining archives. No new email or trading actions. Candidate shortfall and unknown evidence thresholds are research markers, not confirmed broker alerts. Bridge V199 unchanged.

Optional C:\MCExtras\StopLossResearch.ini:
```ini
[Research]
Enabled=1
CandidateDelaySeconds=30
UnknownDelaySeconds=120
```
Uses existing Watchdog refresh cadence, not a separate 5-second poll. Thresholds 5–3600 seconds. Episode timers reset on restart; TSV persists. Existing alerts unchanged. Research output includes account and order identifiers; handle privately. No broker residency, exchange or environment confirmation; no recovery claim. Saxo untested. Logging errors are isolated and may prevent output; verify file creation. No UI settings or full alert integration yet.
