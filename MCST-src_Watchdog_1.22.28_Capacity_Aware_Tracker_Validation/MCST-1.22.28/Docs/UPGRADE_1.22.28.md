# MCST-Watchdog 1.22.28 / Bridge V193 — capacity-aware guided validation

Fix the reported 10000-slot Accounts preflight rejection. Accept up to 100000 capacity slots, matching the existing normal reader bound. Do not equate capacity with non-empty data rows. Preflight reports all page capacities before any private getter calls.

Full guided reads visit every slot, including rows after empty gaps, in row-aligned UI callbacks of at most 128 slots, yielding after roughly 50 ms once a row completes. A checked 2-second chunk budget and 120-second page budget bound the scan; a running private call cannot be forcibly preempted. Each chunk rechecks identity and capacity; results are combined only after complete coverage. Escaped text plus row framing is bounded to 3 MiB in aggregate, below the unchanged 4 MiB protocol payload limit. Client waits allow 150 seconds per request and 420 seconds for three commit rechecks; elapsed time and cancellation remain available. Output/audit capacity increased.

Cell, row, full table, manual UI comparison and repeated complete reads still precede profile enablement. No guessed offsets or ABI changes. Existing profiles retain minimum_bridge_build=191. Normal monitoring scan policy, AutoTrading, process classification and Learn MC button conditions are unchanged.

Build Release x64 in Visual Studio 2022. Stop MC before replacing the loaded DLL; update both EXE and Bridge, restart, verify V193, then use Test Tracker. Compare returned non-empty rows, not allocated capacity. Copy results copies to the clipboard. See PAIVITYS_1.22.28_FI.md for Finnish instructions.

Validated with mocked Win32/MC: the entire three-page 10000-slot workflow through profile save; sparse late data; yielding; aggregate payload rejection; total deadline; disconnect; previous rejection and persistence tests. No native Windows/MSVC/MC validation or prebuilt binaries. This removes the observed capacity blocker; it does not assert that private ABI calls work on the actual host.

