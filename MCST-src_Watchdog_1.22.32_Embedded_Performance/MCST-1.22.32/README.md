# MCST-Watchdog 1.22.32

Source-only candidate based on 1.22.31. Trading Performance now opens inside the existing dashboard tab area. It includes a centered year, calendar-year navigation, a concise native table of result-contributing events, and persistent last selections.

- [Update, build and acceptance instructions](UPDATE_1.22.32.md)
- [Validation results and limitations](BUILD_VALIDATION_1.22.32.txt)
- [Repeatable tests](Docs/TESTING_1.22.32.md)
- [Offline interactive companion](Preview/MCST_Watchdog_1.22.32_Preview.html) — fictional sample data, separate browser preferences
- [Earlier release history](CHANGELOG.md)

No Windows binary is included. Build MCST.sln using Visual Studio 2022, Release / x64, then run Tools\Validate-Release.ps1 and the Windows acceptance checks in the update instructions. The preparation environment had no Windows/MSVC compiler or native Windows runtime. Automated component tests use substituted Win32/GDI calls; they do not prove native visual rendering.

Keep the existing Bridge V195, compatibility profile, INI files and TradingData. Collection and database schema are unchanged. The new last selections live in the existing INI under [TradingPerformance]. No new MultiCharts learning is required for this UI update.

All interface text follows the existing application's English convention. The HTML companion is not a native Windows screenshot or a connection to MultiCharts.
