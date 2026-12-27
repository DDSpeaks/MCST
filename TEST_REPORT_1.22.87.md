# Portable validation — 1.22.87 / V208

PASS: full portable regression runner (C++ with substituted Win32/MC
primitives where applicable, actual SQLite, JavaScript mock DOM and
Python harnesses), 455 static source/package checks.
See VALIDATION_1.22.87_PORTABLE.log for the output.

New targeted cases cover five-page confirmation, full sparse Orders with a
late populated slot, sample limits, coordinate identity/content changes,
repeat stable/changed candidate, prohibition on mapped profile writing,
explicit PID, queue ordering and candidate report UI routing.

The user-supplied 1.22.86 report is a baseline only; not included in this
package because it may contain private trading/account information.
No MSVC build, native MC 17 runtime, broker acceptance, pixel test,
live Orders/stop verification, or production profile authorization took place.
