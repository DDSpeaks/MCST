# 1.22.49 instrument field research

This is a research source candidate, not a verified Windows binary release.

## Run

1. Build the Developer configuration as Release x64 in Visual Studio.
2. Keep the existing Bridge V196 from 1.22.48. No Bridge protocol or PowerLanguage changes are required for this UI inventory.
3. Put `Tools/Read-TrackerInstrumentFields.ps1` in a `Tools` folder beside the built Watchdog executable. The source-tree executable can also discover Tools in up to four parent directories. The portable builder copies it automatically.
4. Open Order and Position Tracker in the same MultiCharts instance. Keep representative rows available and avoid changing filters during capture.
5. In Developer Mode, click **Instrument Scan** (replaces the old Tracker Capture button). It writes a fresh Bridge reference and launches a separate PowerShell worker.
6. The output folder opens when the worker finishes. Keep the complete folder, including SUMMARY.txt, instrument-fields.json, per-page JSON files, bridge-reference.txt and any status/error/timeout files. Send that folder for field mapping analysis.

You can run `Tools/Read-TrackerInstrumentFields.ps1` directly with Windows PowerShell, without rebuilding Watchdog, using `-TrackerProcessId <MultiCharts PID>` if multiple instances exist. A direct run does not include the Bridge reference. An unsigned script may require the normal local PowerShell script-approval procedure; the launcher does not bypass execution policy.

## Evidence collected

Recognized tabs: Accounts, Orders, Open Positions, Strategy Positions, Positions History, Logs and Alerts. Every UIA grid column is collected, regardless of the production schema. Header names, coordinates and raw values are retained. The control tree is also recorded when no GridPattern exists, so unsupported table providers can still expose evidence. Nodes with potentially relevant names are highlighted as unverified field candidates in SUMMARY.txt.

The scan selects tabs and attempts to restore their original selection. It never clicks order controls, invokes unknown private methods, edits cells or writes to MultiCharts memory. Password fields and editable control values are omitted. Account and trading data are intentionally present in this local research output.

## Limits and meaning

Only fields exposed by the UI provider are enumerated. Hidden column definitions and private instrument properties are not discovered by this tool. Current Tracker filters and history date ranges apply. Grid limits are 2,000 rows, 128 columns and 4,096 characters per value; control-tree traversal is capped at 5,000 nodes per page. The isolated provider worker is killed after 90 seconds; if killed, manually check the original tab. Partial files and a timeout marker remain.

Values are live observations, not an atomic snapshot. A column named Currency does not establish whether it means quote, account or reporting currency. No captured field is automatically promoted to instrument terms, stop protection or P/L conversions. Full all-instrument metadata automation remains pending evidence from an actual MultiCharts run.

## Validation

Portable calculation, parser and mocked UI regression suites passed. Source/package checks passed after updating version expectations. PowerShell parsing/execution, Validate-Release.ps1, the Windows/MSVC build and real MultiCharts/UIA capture could not be run in this Linux environment. Those checks remain required before release publication. No binaries are shipped.
