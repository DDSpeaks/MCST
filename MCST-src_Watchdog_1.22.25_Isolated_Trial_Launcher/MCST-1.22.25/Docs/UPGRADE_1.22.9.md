# MCST-Watchdog 1.22.9 upgrade and acceptance

1. Copy the contents of `MCST-1.22.9` into the existing solution root or open the included solution from the extracted folder.
2. Open `MCST.sln` in Visual Studio 2022.
3. Select `Release | x64` and build the complete solution.
4. Run `MCST-LogicTests.exe`.
5. Stop the running Watchdog before replacing the installed executable. Preserve the existing `MCST-Watchdog.ini` and `MCST-Compatibility.ini`.
6. Start Watchdog and confirm version 1.22.9.
7. On an MC17 test environment, use `Auto Learn MC...` only with one idle chart and no open position or pending live order. Start with that chart AutoTrading ON, then toggle the same chart OFF, ON, OFF, ON as prompted. Watchdog captures automatically; no AT Capture/AT Finish clicks are required.
8. Confirm the profile is saved only if the result reports one uniquely verified candidate. If the result remains ambiguous or inconclusive, no profile is activated.
9. Inspect `C:\Temp\MCST-Watchdog\AutoTradingResearch.txt`.

The observer is passive: it does not switch AutoTrading or send input to MultiCharts. Do not test by toggling a chart that controls a live position or pending order.

This is a source package only. Do not deploy until the Windows build and MC17 live acceptance checks pass.
