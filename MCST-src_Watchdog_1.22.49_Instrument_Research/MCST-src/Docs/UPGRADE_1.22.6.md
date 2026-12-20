# MCST 1.22.6 upgrade and acceptance

Copy the CONTENTS of MCST-1.22.6 into the existing solution root. Reload/reopen
MCST.sln, Rebuild Release/x64, run MCST-LogicTests.exe and the release checks.
Stop Watchdog before replacing C:\MCExtras\MCST-Watchdog.exe. Confirm version
1.22.6 and retain both user INI files. Bridge V183 implementation is unchanged.

## Changes

No-main-window MC processes remain detected, counted, listed and monitored but
their missing main window alone never contributes WARNING or CRITICAL. Other
queue, CPU/resource, memory and disappearance checks are unchanged. A real
unresponsive main window retains the three-observation CRITICAL threshold.

Learn MC version… uses only the completed compatibility result Update required.
Initial Checking/Waiting/UNKNOWN and Verified/Auto-adapted/Limited keep it hidden,
regardless of AutoTrading UNKNOWN or monitoring enabled/disabled. The existing
learning menu and guided flow remain available. Unsupported version readings
still show the button once compatibility reports Update required.

## Windows acceptance (not run here)

1. Start with four recognized MC main windows and one no-window PID. Expect
   4 instances + 1 other MC process. After at least three refreshes, missing
   window alone must leave MC Health OK and must not trigger a warning email.
2. Verify all PIDs remain in the row detail popup and report classification.
   Real queue/resource alerts and unresponsive-main-window CRITICAL remain active.
3. Start/restart with the already supported/learned MC build: button must remain
   hidden from the first frame, through Checking, to Auto-adapted/Verified.
4. A transient failed AutoTrading read with compatibility Limited must not expose
   the learning button. AutoTrading UNKNOWN alone must not expose it either.
5. In an actual unsupported-build/profile failure (Update required), the button
   must appear and start the existing guided learning without Developer mode.
6. Confirm the active strategy count still matches the live setup (previously 61)
   and the learned profile is reused. Learning budgets remain 256 MiB raw object
   data per snapshot and 65,536 candidates; at most nine snapshots.
