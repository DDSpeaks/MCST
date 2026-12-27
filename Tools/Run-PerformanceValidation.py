#!/usr/bin/env python3
"""Portable validation. Win32/COM provider substitutes do not replace a Windows build/live test."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]

def run(arguments):
    subprocess.run(arguments, cwd=root, check=True)

with tempfile.TemporaryDirectory(prefix='mcst-performance-') as directory:
    suites = [
        ('native-layout-discovery', ['MCST.Tests/NativeLayoutDiscoveryTests.cpp'], ['-O2']),
        ('pl-telemetry', ['MCST.Tests/PLTelemetryTests.cpp'], []),
        ('pl-writer', ['MCST.Tests/PLTelemetryWriterHarness.cpp'], []),
        ('pl-view', ['MCST.Tests/PLTelemetryViewHarness.cpp'], ['-Wno-misleading-indentation']),
        ('tracker-native-authorization', ['MCST.Tests/TrackerNativeAuthorizationTests.cpp'], []),
        ('autotrading-safety', ['MCST.Tests/AutoTradingSafetyPolicyTests.cpp'], []),
        ('guided-tracker', ['MCST.Tests/GuidedTrackerSessionHarness.cpp'], []),
        ('tracker-ui', ['MCST.Tests/TrackerValidationUiHarness.cpp'], ['-pthread']),
        ('stop-research', ['MCST.Tests/StopResearchPolicyTests.cpp'], []),
        ('stop-protection', ['MCST.Tests/StopLossProtectionMonitorTests.cpp'], []),
        ('position-continuity', ['MCST.Tests/OpenPositionContinuityTests.cpp'], []),
        ('position-continuity-panel', ['MCST.Tests/OpenPositionContinuityHarness.cpp', 'MCST.Watchdog/TrackerDateParser.cpp'], []),
        ('closed-summary-sync', ['MCST.Tests/ClosedSummarySyncHarness.cpp', 'MCST.Watchdog/TrackerDateParser.cpp'], []),
        ('history-clock-regression', ['MCST.Tests/HistoryClockRegressionHarness.cpp', 'MCST.Watchdog/TrackerDateParser.cpp'], []),
        ('month-fx-regression', ['MCST.Tests/MonthFxRegressionHarness.cpp', 'MCST.Watchdog/TrackerDateParser.cpp'], []),
        ('reporting-currency', ['MCST.Tests/ReportingCurrencyHarness.cpp', 'MCST.Watchdog/TrackerDateParser.cpp'], []),
        ('ecb-fx-policy', ['MCST.Tests/EcbFxPolicyTests.cpp'], []),
        ('ecb-worker', ['MCST.Tests/EcbWorkerHarness.cpp', 'MCST.Watchdog/TrackerDateParser.cpp'], ['-pthread']),
        ('money-policy', ['MCST.Tests/TradingPerformancePolicyTests.cpp', 'MCST.Watchdog/TrackerDateParser.cpp'], []),
        ('currency-recognition', ['MCST.Tests/CurrencyRecognitionTests.cpp'], []),
        ('status-money', ['MCST.Tests/StatusReportMoneyHarness.cpp', 'MCST.Watchdog/TrackerDateParser.cpp'], []),
        ('display-number', ['MCST.Tests/DisplayNumberTests.cpp'], []),
        ('live-stop-fallback', ['MCST.Tests/LiveStopFallbackTests.cpp'], []),
        ('bridge-stop-states', ['MCST.Tests/BridgeStopStateTests.cpp'], []),
        ('instrument-research', ['MCST.Tests/InstrumentResearchTests.cpp'], []),
        ('instrument-ui', ['MCST.Tests/InstrumentScanUiTests.cpp'], ['-Wno-misleading-indentation']),
        ('automatic-bridge', ['MCST.Tests/AutomaticBridgePolicyTests.cpp'], []),
        ('printing', ['MCST.Tests/PerformancePrintPolicyTests.cpp'], []),
        ('strategy-stops', ['MCST.Tests/StrategyStopLogTests.cpp'], []),
        ('currency-groups', ['MCST.Tests/CurrencyGroupsTests.cpp'], []),
        ('performance-history', ['MCST.Tests/PerformanceHistoryPolicyTests.cpp'], []),
        ('open-policy', ['MCST.Tests/OpenPerformancePolicyTests.cpp'], []),
        ('orders', ['MCST.Tests/OrdersAccessibilityTests.cpp'], ['-Wno-misleading-indentation']),
        ('closed-panel', ['MCST.Tests/TradingPerformanceHarness.cpp', 'MCST.Watchdog/TrackerDateParser.cpp'], []),
        ('open-panel', ['MCST.Tests/OpenPerformanceHarness.cpp', 'MCST.Watchdog/TrackerDateParser.cpp'], []),
        ('history-panel', ['MCST.Tests/PerformanceHistoryHarness.cpp', 'MCST.Watchdog/TrackerDateParser.cpp'], []),
        ('tabs', ['MCST.Tests/HistoryTabsLayoutTests.cpp', 'MCST.Watchdog/DashboardLayout.cpp'], []),
        ('placement', ['MCST.Tests/ReportTabWindowPlacementTests.cpp'], []),
        ('history-context', ['MCST.Tests/HistoryTradeContextTests.cpp'], []),
        ('monthly-chart', ['MCST.Tests/MonthlyChartPolicyTests.cpp'], []),
        ('entry-value', ['MCST.Tests/EntryValuePolicyTests.cpp'], []),
    ]
    for name, sources, flags in suites:
        executable = str(Path(directory) / name)
        run(['g++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-pedantic',
             '-I', 'MCST.Tests/Win32ValidationMocks', *flags, *sources, '-o', executable])
        run([executable])
run(['python3', 'MCST.Tests/TradingPerformanceSqlTests.py'])
run(['node', 'MCST.Tests/PerformancePreviewTests.js'])
run(['python3', 'MCST.Tests/RunAutomaticBridgeHarness.py'])
run(['python3', 'MCST.Tests/RunCompatibilityResearchHarness.py'])
run(['python3', 'MCST.Tests/RunAutoTradingSafetyHarness.py'])
run(['python3', 'MCST.Tests/RunTargetedNativeChartHarness.py'])
run(['python3', 'Tools/Analyze-TrackerAccessibility.py', '--self-test'])
run(['python3', 'Tools/Validate-Source.py'])
print('All portable performance validations passed. Native Windows/MSVC and live MC acceptance remain required.')
