# MCST-Watchdog 1.22.42

MSVC build fix: replaces deprecated codecvt/wstring_convert with checked Windows UTF-8 conversion APIs in the log reader and print exporter. Makes the monthly-chart integer-to-floating conversions explicit. Report behavior and strategy code are unchanged.

Source-only candidate. Portable tests are recorded in BUILD_VALIDATION_1.22.42.txt. Native Windows/MSVC rebuild remains required. Keep INI, TradingData and Bridge V195. Printing instructions remain in UPDATE_1.22.41.md.
