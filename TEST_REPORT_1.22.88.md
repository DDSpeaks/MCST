# Portable validation — 1.22.88 / V209
PASS: 41 C++ test suites and 461 static source/package checks, with SQL, JS and Python/Win32 mock harnesses.
Portable suite result is in VALIDATION_1.22.88_PORTABLE.log. Mocked Win32
process reads and synthetic PE images do not verify a native Windows build.
Current static layout recognizes both exact RTTI table sets and the shared
setter. Targeted actual scanner harness covers wrapper/base objects,
no objects, partial identity, invalid value, unreadable regions, two-process
fail-closed rejection, and explicit selected PID. No live trading,
native MC runtime, current stop coverage, or production profile approval.
Prior .87 measured 2471 history rows; user's own full export independently
confirmed all eight fields, in sequence, after numeric display normalization.

Actual old/new image offline analysis: current wrapper 0xAC9020, base 0xC1D7E0, shared setter 0x6BE280; old wrapper 0xA46190, base 0xB94B38, setter 0x65D3D0. Both 13+13 aliases, candidate byte +0x18A. This does not establish runtime object population.
