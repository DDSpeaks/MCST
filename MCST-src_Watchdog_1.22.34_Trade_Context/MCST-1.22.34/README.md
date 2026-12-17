# MCST-Watchdog 1.22.34

Restores Long/Short in the month event table and fixes quantity/Entry value for Flat closures by using stored pre-close position states. Entry value remains immediately before Result. Monthly P/L sums and event selection are unchanged.

- [Behavior, data evidence and build/update instructions](UPDATE_1.22.34.md)
- [Validation results](BUILD_VALIDATION_1.22.34.txt)
- [Repeatable tests](Docs/TESTING_1.22.34.md)
- [Offline illustrative preview](Preview/MCST_Watchdog_1.22.34_Preview.html)

Source only; no EXE or native Windows visual verification is included. Build MCST.sln with Visual Studio 2022, Release / x64, and run Tools\Validate-Release.ps1. Keep Bridge V195, INI files, compatibility profile and TradingData. No Orders native reader is introduced; direction is reconstructed from existing stored Position History. Missing or ambiguous context stays unavailable.
