# MCST 1.22.5 upgrade and acceptance

Copy the CONTENTS of MCST-1.22.5 into the existing solution root. Reload/reopen
MCST.sln, Rebuild Release/x64 and run MCST-LogicTests.exe plus the release checks.
Stop Watchdog before replacing C:\MCExtras\MCST-Watchdog.exe. Confirm version
1.22.5. Preserve both user INI files. Bridge V183 implementation is unchanged.

## Window/process distinction

All MultiCharts.exe/MultiCharts64.exe PIDs are still monitored. The UI calls
processes with a recognized MC main window "instances" and displays the rest as
"other MC processes". This is based on the existing main-window detector; hidden
or minimized main windows still count if recognized. A no-window process is not
assumed to be useless, hung or safe to terminate.

Health detail groups the PIDs. Reports include per-PID window classification.
A missing window has untested UI response, not failed UI responsiveness.
Missing-window and unresponsive-window histories are separate. Existing three-
sample WARNING (missing window) and CRITICAL (real unresponsive window) remain.
Other queue, CPU, resource, memory and disappearance monitoring remains active.
AutoTrading discovery, strategy counts, controlled learning and profiles unchanged.

## Windows acceptance (not run in Linux)

1. Four recognized MC main windows plus one no-window PID: expect 4 instances +
   1 other MC process. Confirm all five PIDs appear in details/report. No-window
   PID must say UI response not tested, not main window not responding.
2. After three missing-window observations, retain WARNING with the correct
   no-main-window explanation. No-window process is not counted as unresponsive.
3. A real unresponsive main window is listed by PID and becomes CRITICAL after
   three actual failed probes. On recovery its unresponsive history resets.
4. A window appearing for a formerly no-window process moves it to the instance
   group and starts fresh responsiveness observations. No prior missing samples
   are inherited as unresponsive observations.
5. No MC processes: retain CRITICAL. Disappearance, CPU/resource and queue checks
   still include every MC PID. Minimized recognized windows remain instances.
6. AutoTrading should still show the confirmed count (61 in the prior live check)
   with unchanged settings and strategies. Confirm learned profile reuse.
7. Check minimum and maximized layouts, detail popup, saved report and report
   email content. Email delivery behavior is unchanged; no new sends are added.

Learning budgets (retained from 1.22.3): 256 MiB raw prefixes per snapshot across
all processes and 65,536 retained candidates. Five snapshots allow up to 1.25 GiB
raw object data; nine up to 2.25 GiB plus containers and temporary memory.
