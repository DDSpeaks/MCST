# MCST-Watchdog 1.22.29 / Bridge V194 — confirmation and results export

Fix the guided Tracker UI workflow after the successful 1.22.28 native read test. Retain per-page observed row counts and comparison checkboxes across page changes and rejected confirmations. Display the full read's non-empty row count. Supply the exact reference cell from that same complete result through a read-only field, avoiding retyping/encoding/control-character mistakes; explicit manual comparison and the observed row count are still required.

Show named page stages, detailed Confirm rejection reasons, and an actionable list of Save blockers beside Recheck and save profile. Empty Positions is supported with observed count 0; all-empty sessions remain blocked. Restarting an active test asks before discarding progress. The existing cell/row/full-table/manual-confirm/repeated-read/profile-enable safeguards are retained. Profile minimum bridge build remains 191.

Copy results retries a busy clipboard asynchronously and reports success or failure. Save results... provides a user-selected UTF-8 text file with confirmation states, counts, cached page results and bounded history; creation, short write and flush failures are reported. No automatic research dumps. Export remains available after successful profile save. Confirm/Save occupy one button row, export/Close a second row, with separate status/error text.

Build Release x64 with Visual Studio 2022; replace EXE and loaded Bridge DLL with MC stopped, then restart and verify V194. Follow PAIVITYS_1.22.29_FI.md. Normal monitor, AutoTrading, process classification, native offsets and 1.22.28 chunked capacity-aware scans are unchanged. Comdlg32.lib is linked explicitly for the new save dialog.

Validation: source/package checks, portable policy tests, actual UI implementation component harness with Win32/transport/clipboard/file-dialog substitutes, and the Bridge session harness. Tests cover correcting a rejected confirmation; per-page draft retention; exact reference request; two non-empty pages plus empty Positions through enablement/commit; all-empty rejection; clipboard busy/allocation/set failures; file create/short-write/cancel; export after save. Both component harnesses passed ASan/UBSan with leak detection disabled. No native Windows/MSVC or Windows UI test was run; source only.

Test-only MCST.Tests/Win32ValidationMocks must never be added to a Windows product include path. Standalone Linux harness commands are documented in Docs/TESTING_1.22.29.md.

