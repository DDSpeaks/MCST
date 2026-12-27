# 1.22.86 evidence and remaining blockers

The attached 1.22.85 report was passive only (ACTIVE=0, NATIVE_TRIAL=0).
See NATIVE_DISCOVERY_1.22.85.md for the previous offline binary witnesses.
This release does not claim a new independently verified DLL or an actual MC runtime result.

The identified provider method RVA 0x165430 has branches with indirect calls
and allocation. Calling it directly to infer row count is not justified by
the passive report. The live provider identity is now an additional getter
gate for the exact current image, and its range evidence remains passive.
Zero provider descriptors is not an empty position/account proof.

The automated guided test uses the existing chunked getter route only after
explicit isolated paper-test consent, stops at failure or cancellation, and
requires human comparison before full scans. It records non-empty slot
observations with the first and last index to support sparse row diagnosis.
Even full capacity scans may include headers, placeholder rows, or omitted
index 0; they aren't proof of real record totals, complete Orders, or stops.
Unknown future layouts remain discovery candidates only. Production profile
writing for the mapped trial is blocked.

Charting's separate controlled transition test is unchanged from 1.22.85.
The end goal of universal automatic profile validation remains unachieved:
real MC counts, complete Orders, runtime correctness, controlled Charting
transitions, restart and multi-process checks are still required.

Earlier accessibility report for 1.22.83 failed at Get-Process -Id. The
exact reason (e.g. stale PID or access failure) is not known. The optional
PowerShell helper now checks the target before prompting through pages,
lists visible candidate PIDs on failure, and requires explicit reselection.
