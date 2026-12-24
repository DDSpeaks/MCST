# Test report
Executed on Linux: `g++ -std=c++17 MCST.Tests/StopLossProtectionMonitorTests.cpp -o /tmp/sltest && /tmp/sltest` — exit 0. Checks working candidate, duplicate ID, Received, stale and empty orders. No live orders used.
Not executed: Visual Studio build, Windows UI, MC integration, broker tests, full incident replay, migration, email and regression suite. Windows/MC runtime unavailable; incident engine not implemented. Release validation not run. This package is a partial source prototype, not a validated release.
