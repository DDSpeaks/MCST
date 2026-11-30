# 1.22.27 — Tracker anchor diagnostics

Diagnostic-only update to 1.22.26, Bridge V192. No ABI offsets, row limits, accepted fingerprints, getter identity, or profile authorization rules changed. Existing guided profiles retain minimum_bridge_build=191.

Guided preflight now reports the first failed anchor independently: page/grid pointer read or null, grid vtable mismatch, getter pointer mismatch, mirrored row reads/mismatch, actual capacity overflow, or getter code identity. Evidence includes PID, page index, addresses, expected pointers, and decimal/hex row values. Rejected anchors never invoke the private getter or write profiles.

Build Release x64 with Visual Studio 2022. Replace both EXE and Bridge DLL with MC stopped, restart MC, verify V192, then run Test Tracker preflight and paste Copy results. Clipboard output is not a saved research file. This release diagnoses the reported Accounts rejection; it does not claim native compatibility is fixed.

