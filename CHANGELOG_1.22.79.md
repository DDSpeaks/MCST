# Watchdog 1.22.79 — passive MultiCharts compatibility research

- Bridge V200 (protocol V2 unchanged). The guided validation recipe remains restricted to its original exact ATOnPTracker fingerprint, vtable, getter bytes, window, row and table checks.
- Unknown Tracker fingerprint: Test Tracker Start / restart preflight now returns passive research evidence, with ACTIVE=0. No native getter calls, UI-thread dispatch, witness imports, or profile writes in this branch. Existing approved recipes are unchanged.
- Report includes actual module fingerprint, RTTI vtables for TabView, Accounts, Open Positions, Logs, Positions History and FlexGrid, bounded candidate getter byte capture, and candidate live page/grid offsets if the exact Tracker window can be linked. Historical row offsets are explicitly not verified.
- Watchdog recognizes supplied MC 17.0.30625.400 fingerprints for diagnostics only. AutoTrading still needs controlled field learning on a new Charting image. No new trusted ABI or boolean offset is shipped.
- Test Tracker presents research-only status and disables read/confirm/save-profile actions. Save results defaults to C:\MCExtras; normal profile approval unchanged.
- Offline PE/RTTI inventory tool and actual supplied-image evidence included (no vendor DLLs).
- Corrected stale release validator/workflow version stamps and kept supplied GitHub workflow, publisher script, .gitignore and .gitattributes.
- Portable test-only Windows mock disables the existing 1.22.78 stop-research writer during panel regression tests; its production behavior is unchanged (one misleading-indentation line split only).
