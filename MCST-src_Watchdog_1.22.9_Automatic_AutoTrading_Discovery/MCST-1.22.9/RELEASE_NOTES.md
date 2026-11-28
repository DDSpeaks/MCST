# MCST 1.22.9 GitHub Publication-Ready Package

## 1.22.9 — automatic passive AutoTrading discovery

- Replaces repeated manual AT Capture/AT Finish steps in the normal Learn MC Version workflow with a bounded background observer.
- Samples the baseline candidate object set every five seconds for up to fifteen minutes.
- Ignores samples where no candidate boolean field changed, so idle polling does not consume the nine-snapshot evidence budget.
- Runs candidate analysis only when new evidence has arrived.
- Keeps ambiguous sessions active for additional controlled transitions, but only activates a compatibility profile when exactly one candidate passes the existing strict verification policy.
- Writes the full research history to `C:\Temp\MCST-Watchdog\AutoTradingResearch.txt`.
- Does not change AutoTrading, send UI input, place orders, or write MultiCharts process memory. The user must toggle one suitable idle test chart OFF/ON as instructed.
- Retains the 1.22.8 object identity diagnostics, Tracker Bridge V183, Protocol V2, and all other existing features.

## 1.22.9 source package validation

This source package has passed static source/package checks and portable C++17 policy tests. Windows Visual Studio 2022 Release x64 build, Windows MCST-LogicTests, live MC17 research, and UI verification remain required. No EXE/DLL binaries are included.

---

# MCST-Watchdog 1.22.9 source package

## 1.22.9 — controlled-learning object identity diagnostics

- Extends the AutoTrading research report with the exact PID, process window title, object address and per-snapshot boolean history for each strictly verified candidate.
- Makes clear when multiple verified byte offsets belong to the same process/object, preventing them from being interpreted as 15 independent controls.
- Adds instructions for separate single-chart research sessions and saving each report before starting the next session.
- Does not change the production AutoTrading reader, compatibility profile acceptance gate, MC16 profile, Tracker Bridge V183, Protocol V2, or Tracker Snapshot logic.
- Does not automatically choose a candidate or write a production profile when the result remains ambiguous.

## Validation and deployment

Portable policy tests and source/package checks are included. Windows/MSVC Release x64 build, MCST-LogicTests, live MC17 research, and UI verification remain required before production deployment. No EXE/DLL binaries are included.
