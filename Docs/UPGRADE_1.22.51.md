# MCST-Watchdog 1.22.51 - native Orders and QuoteManager research

Instrument Scan now requests Bridge command 57 (CaptureInstrumentResearch) from the exact selected MC process. Bridge internal build is V197; Protocol V2 framing is unchanged. Rebuild Watchdog and the Bridge DLL together. The existing PowerLanguage host exports are unchanged; no new indicator or input is needed for this research.

## Run and files

Build ReleaseDeveloper | x64 in Visual Studio 2022. Deploy the rebuilt Bridge DLL using the established stopped-instance procedure; do not overwrite a DLL loaded by a running live-trading instance. Verify Watchdog reports Bridge V197. Preserve existing configuration and strategy settings.

Open Order and Position Tracker at Orders. Also open QuoteManager at its symbol list (or an already-open instrument properties window). Do not edit properties or filters during capture. In Watchdog Developer Tools click Instrument Scan once. Leave the application open until the folder opens.

Each scan creates a timestamped folder under C:\MCExtras\InstrumentResearch. Send that whole folder as ZIP.

- SUMMARY.txt: coverage, Bridge command status, QuoteManager discovery and UI failures.
- NativeTrackerResearch.txt: native Bridge research, candidate page types/offsets and coordinate-labelled cell samples. A BLOCKED or PARTIAL result is evidence, not successful Orders extraction.
- QuoteManager_N.txt: exposed labels/cells from an already-open QuoteManager window. It does not open dialogs, invoke commands or edit settings. Editable and password values are omitted. Hidden fields and private databases are not read.
- Bridge.txt and the older Grid_N.txt/Orders.txt: available reference data and UI fallback results.

The native sampler runs on the Tracker UI thread, behind the existing exact current-profile, getter-code and window-link checks. It prioritizes Orders RTTI candidates, then other known page identities. Candidate page/grid offsets are evidence only and are never saved as approved production profiles. Unknown functions are never invoked.

Bounds: tab-pointer region 0x20..0x200, page-pointer region 0x20..0x300, at most eight grid samples, 24 row slots and columns 0..31 per grid, 2048 characters per cell with guard checks, mirrored row-capacity agreement and a 1 MiB output budget. A two-second shared UI sampling budget/cancellation applies between calls. Provider/RTTI calls are not a hard real-time guarantee. These samples do not establish all available columns or actual header semantics. Unsupported coordinates or a getter error stop sampling; partial evidence remains marked.

QuoteManager uses exposed Windows UI Automation only, with an executable-name check (QuoteManager.exe/QuoteManager64.exe), at most eight windows, 2000 nodes, and a soft 15-second shared budget. Grid samples retain the previous 100-row/128-column limits. This is a separate capability test because the verified Tracker getter cannot be assumed valid for QuoteManager. Instrument category, exchange, currency, point value and tick-size labels are sought; availability is not promised. No UI evidence is fed into production valuations.

Qty Left is now accepted as an alias of Quantity Left by the existing Orders UI reader. The alias alone does not solve a missing UI GridPattern.

Portable tests compile/exercise the actual new native sampler with substituted host primitives and the actual QuoteManager inventory with substituted Windows/UIA providers, alongside existing regression suites. Windows/MSVC compilation, PowerLanguage/MultiCharts runtime and actual QuoteManager capture remain required; no rebuilt binaries are supplied. No strategy code, orders or instrument settings are changed by this package.
