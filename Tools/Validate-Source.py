#!/usr/bin/env python3
"""Portable source/package checks; does not replace Windows/MSVC validation."""
from pathlib import Path
import re
import xml.etree.ElementTree as ET

root = Path(__file__).resolve().parents[1]
checks = 0

def require(condition, message):
    global checks
    if not condition:
        raise SystemExit('FAILED: ' + message)
    checks += 1


def read(path):
    return (root / path).read_text(encoding='utf-8-sig')

for project in root.rglob('*.vcxproj'):
    document = ET.parse(project)
    ns = {'m': 'http://schemas.microsoft.com/developer/msbuild/2003'}
    guid_pattern = r'\{[0-9A-Fa-f]{8}(?:-[0-9A-Fa-f]{4}){3}-[0-9A-Fa-f]{12}\}'
    for group in document.getroot().findall('m:ItemGroup', ns):
        require(not group.findall('.//m:ItemGroup', ns), f'{project.name}: nested ItemGroup')
    for reference in document.findall('.//m:ProjectReference', ns):
        metadata = reference.findall('m:Project', ns)
        require(len(metadata) == 1, f'{project.name}: missing/duplicate Project GUID metadata')
        guid = metadata[0]
        require(len(guid) == 0, f'{project.name}: Project GUID metadata contains XML elements')
        require(re.fullmatch(guid_pattern, (guid.text or '').strip()) is not None,
                f'{project.name}: invalid Project GUID metadata')
        referenced_path = project.parent / reference.get('Include', '').replace('\\', '/')
        require(referenced_path.is_file(), f'{project.name}: reference target missing')
        target_guid = ET.parse(referenced_path).find('.//m:ProjectGuid', ns)
        require(target_guid is not None and (target_guid.text or '').strip().lower() == guid.text.strip().lower(),
                f'{project.name}: reference GUID differs from target ProjectGuid')
    for node in document.iter():
        name = node.tag.split('}')[-1]
        target = node.get('Include')
        if name in ('ClCompile', 'ClInclude', 'ResourceCompile', 'ProjectReference') and target:
            require((project.parent / target.replace('\\', '/')).is_file(), f'{project.name}: missing {target}')
    require('stdcpp17' in project.read_text(encoding='utf-8-sig'), f'{project.name}: missing C++17')

rc = read('MCST.Watchdog/MCST.Watchdog.rc')
require('FILEVERSION 1,22,89,0' in rc and 'PRODUCTVERSION 1,22,89,0' in rc, 'Watchdog version resource')
bridge_rc = read('MCST.TrackerBridgeHost/MCST.TrackerBridgeHost.rc')
require('FILEVERSION 1,0,210,0' in bridge_rc, 'Bridge version resource')
source = read('MCST.TrackerBridgeHost/MCTrackerBridge.cpp')
require('kBridgeVersion = 210' in source, 'Bridge runtime version')
trace = source[source.index('    void AppendExecutionTrace('):source.index('    std::wstring Lower(')]
require(not re.search(r'ofstream|WriteFile|CreateFile|CreateDirectory', trace), 'Bridge trace still performs disk writes')
require('WritePrivateProfileStringW(L"Compatibility", L"schema_version"' not in source,
        'Bridge must not compete for shared schema metadata')
require('Witness.TrackerGetter-' in source and 'codeHex == stored.data()' in source,
        'Tracker getter must compare full code bytes')
require('HasTrackerGetterWitness(snapshot, possibleMethod)' in source,
        'Dynamic Tracker method is not backed by a trusted witness')
require('state.firstComplete < 1000' in source, 'Tracker needs two separated complete snapshots')
require('profile.mode != L"dynamic_rtti"' in source, 'Only newly discovered Tracker profiles should be cached')
startup = read('MCST.Watchdog/main.cpp')
require('maximumBytes = 256 * 1024' in startup, 'Missing fatal file cap')
require('text.rfind(L"FATAL", 0) == 0' in startup, 'Successful startups must stay in memory')
require('L"C:\\\\Temp\\\\MCST-Watchdog-Startup.log"' not in startup, 'Duplicate startup log remains')
require('Learn updated MultiCharts...' in startup, 'Normal-build compatibility learning unavailable')
require('g_app.config.statusReportArchiveLocally' in startup, 'Scheduled local archive must be optional')
config = read('MCST.Watchdog/AppConfig.cpp')
require('L"archive_locally", false, changes' in config, 'Missing archive setting normalization')
require('MCST-Watchdog-ConfigNormalization.log' not in config, 'Unbounded normalization disk log remains')
learner = read('MCST.Watchdog/AutoTradingReader.cpp')
require('IsLearnableControlledField(g_dynamicResearchSnapshots' in learner, 'Live code does not use tested learning gate')
require('ShouldContinueAmbiguousLearning(verified.size(), snapshots, kMaximumResearchSnapshots)' in learner, 'Ambiguous learning continuation policy is not used')
require('STRICTLY VERIFIED CANDIDATE FIELDS' in learner and 'MORE_TRANSITIONS_REQUIRED' in learner, 'Ambiguous learning diagnostics/continuation marker missing')
require('kMaximumPolls' not in startup and startup.count('CaptureAutoTradingResearchSnapshot(') == 1 and 'FinishAutoTradingResearchSession(path,diagnostic,true,on,off)' in startup, 'Manual-only research routing')
require('No candidate boolean state change detected' in learner and 'GetAutoTradingResearchSnapshotCount' in learner, 'Automatic observer must ignore idle polls and expose bounded evidence count')
require('appendSectionEvidence(L"Accounts"' in startup and 'pages_failed=' in startup and 'seh_failures=' in startup, 'Tracker per-section diagnostics missing')
budget = read('MCST.Shared/LearningResourceBudget.h')
require('kMaximumResearchSnapshots = 9' in learner and
        'kLearningSnapshotObjectBytes = 256u * 1024u * 1024u' in budget and
        'kLearningSnapshotCandidates = 65536' in budget,
        'Missing expanded bounded research budget')
require('LearningSessionPolicy.h' in read('MCST.Watchdog/MCST.Watchdog.vcxproj') and
        'LearningSessionPolicy.h' in read('MCST.Tests/MCST.Tests.vcxproj'),
        'Learning session policy header missing from project files')
require('mcst::CheckLearningObjectBudget(totalObjects, totalCandidates)' in learner,
        'Live discovery must use tested research budget')
require('object-data limit (256 MiB per snapshot)' in learner and
        'candidate limit (65,536 per snapshot)' in learner and
        'detected MultiCharts processes:' in learner and 'current PID:' in learner,
        'Research limit diagnostics must distinguish limit and population')
require('scan found no readable candidate objects' not in learner,
        'Misleading generic discovery failure remains')
require('RefreshDynamicResearchObjects' in learner, 'Captures must reuse bounded baseline object set')
manager = read('MCST.Watchdog/CompatibilityManager.cpp')
require('IsApprovedAutoTradingProfileMode' in manager and 'exact_verified_only' in manager and 'dedicated exact mapped reader; external profile blocked' in manager,
        'Exact verified AutoTrading compatibility gate missing')
require('PersistAutoAdaptedCompatibilityProfile(' not in learner and 'IsAutoTradingAggregateReadValid' in learner,
        'AutoTrading candidate persistence or partial success regressed')
require('tracker_uia::TryFallback(candidate)' not in startup and 'unapproved cells not used for monitoring' in startup,
        'Unapproved Tracker UIA data still enters monitoring')
require('TemporaryMailFiles cleanup{ps, bp, sp}' in read('MCST.Watchdog/Email.cpp'), 'Missing RAII mail cleanup')
require('fingerprintCharacters_' in read('MCST.Watchdog/LogAlertEngine.cpp'), 'Missing alert cache text budget')
for resource in ['Assets/WatchdogHeaderLogo.png']:
    require((root / 'MCST.Watchdog' / resource).is_file(), f'Missing embedded asset {resource}')
require(not list(root.rglob('*.ini')), 'Active user INI files must not be packaged')
require(not list(root.rglob('*.exe')) and not list(root.rglob('*.dll')), 'Source package contains unvalidated binaries')
require('BUILD_VALIDATION_1.22.89.txt' in read('Tools/Validate-Release.ps1'), 'Release validation report path is stale')
require('1.21.8' not in read('MCST.Watchdog/main.cpp'), 'Stale running Watchdog version')
# Regressions for the MSVC errors reported from the first 1.22.0 Windows build.
production_start = source.index('    bool BuildV153StatusReportSnapshot(')
prepare_definition = source.index('    bool PrepareDynamicTrackerProfile(')
prepare_calls = list(re.finditer(r'if \(supportedGuidedRecipe && PrepareDynamicTrackerProfile\(snapshot, dynamic\)\)', source))
require(len(prepare_calls) == 1, 'Dynamic preparation must have one production call')
require(prepare_definition < production_start < prepare_calls[0].start(),
        'Dynamic preparation must be defined before its production use')
production_end = source.index('    void AppendV179RecoveryMetadata(', production_start)
require(prepare_calls[0].start() < production_end, 'Dynamic preparation is outside the production reader')
production = source[production_start:production_end]
require(production.index('supportedGuidedRecipe && PrepareDynamicTrackerProfile(') < production.index('FindTabViewObject('),
        'Tracker discovery must be prepared before object lookup')
version_header = read('MCST.Watchdog/MultiChartsVersionDetector.h')
version_source = read('MCST.Watchdog/MultiChartsVersionDetector.cpp').split('void WriteDetectedMultiChartsInfoToIni(', 1)[1]
for member in sorted(set(re.findall(r'\binfo\.(\w+)', version_source))):
    require(re.search(r'\b' + re.escape(member) + r'\s*(?:=|;)', version_header) is not None,
            'Version metadata uses an undeclared member: ' + member)
require('kDeveloperBuild &&' not in startup, 'Constant-expression UI warning regressed')
require('AccessibleObjectFromWindow(window, static_cast<DWORD>(OBJID_CLIENT),' in
        read('MCST.Watchdog/MultiChartsHealthMonitor.cpp'), 'Accessibility object-id conversion regressed')
# Normal-build button: creation, production dispatch, refresh wiring and layout.
visibility = startup.split('    void UpdateCompatibilityLearningButton()', 1)[1].split('    void LayoutButtons', 1)[0]
require('ShouldOfferCompatibilityLearning(g_app.status.compatibility.value)' in visibility,
        'Learning visibility must use the confirmed compatibility result')
require('autoTradingMonitoringEnabled' not in visibility and 'autoTrading.state' not in visibility,
        'Startup UNKNOWN AutoTrading state must not expose learning')
learning_policy = read('MCST.Shared/CompatibilityLearningPolicy.h')
require('return compatibilityValue == L"Update required";' in learning_policy,
        'Learning offered for provisional or supported compatibility')
require('Developer' not in visibility, 'Learning button visibility depends on Developer mode')
create = startup.split('        case WM_CREATE:', 1)[1].split('        case WM_TIMER:', 1)[0]
require(create.index('g_learnMcVersionButton = CreateWindowW') > create.index('g_testEmailButton = CreateWindowW'),
        'Learning button must be created outside Developer block')
require('WS_CHILD | WS_TABSTOP | BS_PUSHBUTTON, 28, 1, 180, 24' in create,
        'Learning button style/initial layout changed')
require('MoveWindow(g_learnMcVersionButton, 28, 1, 180, 24, TRUE)' in startup,
        'Learning button resize layout missing')
# Bounds at minimum client width (conservative: 880) and larger widths.
for width in (880, 904, 1024, 1920, 3840):
    require(28 + 180 < width - 426 and 1 + 24 < 27,
            'Learning button overlaps compatibility indicator/divider')
commands = startup[startup.index('        case WM_COMMAND:', startup.index('    void PaintDashboard')):]
normal_gate, handlers = commands.split('            switch (LOWORD(wParam))', 2)[1:]
require('kButtonLearnMcVersion' not in normal_gate, 'Normal build blocks the learning command')
require('case kButtonLearnMcVersion:' in handlers and
        'if (HIWORD(wParam) == BN_CLICKED) LearnMcVersion(hwnd);' in handlers,
        'Learning click is not dispatched in normal build')
require('else if (rowId == kButtonAutoMenu && command == kMenuAction1)\n            OpenGuidedResearch(hwnd);' in startup,
        'Existing learning menu must share guided workflow')
require('g_app.status = std::move(result->status);\n                UpdateCompatibilityLearningButton();' in startup,
        'Learning visibility is not refreshed after status changes')
require('FindWindowW(L"MCSTGuidedResearch582",nullptr)' in startup,
        'Learning re-entry guard missing')
# Separate MC executable processes from identified main-window instances.
health = read('MCST.Watchdog/MultiChartsHealthMonitor.cpp')
policy = read('MCST.Shared/MultiChartsProcessPolicy.h')
require('mcst::ClassifyMultiChartsProcesses(snapshot)' in health,
        'Health display must use tested window/process classification')
require('processStatus.mainWindowFound && QueryResponsive(mainWindow)' in health,
        'Missing window must not be probed as unresponsive')
require('mcst::UpdateMainWindowObservation(' in health and 'mcst::MainWindowHealth(' in health,
        'Health reader bypasses tested observation histories/thresholds')
require('history.mainWindowMissingSamples, history.unresponsiveSamples' in health,
        'Missing and unresponsive histories must stay separate')
require('++snapshot.unresponsiveProcessCount' not in health,
        'Untested process must not be counted as unresponsive by the reader')
require('mcst::DescribeMultiChartsProcessWindows(snapshot)' in health,
        'Health detail must include classified PIDs')
window_health = policy.split('inline HealthState MainWindowHealth(', 1)[1].split('inline const wchar_t*', 1)[0]
require('HealthState::Attention' not in window_health and 'missingSamples' not in window_health,
        'No-window process must not cause a health warning')
require('found && !responsive && unresponsiveSamples >= 3' in window_health,
        'Real unresponsive-window critical threshold changed')
require('No main window;' in policy and 'UI response not tested' in policy and
        'Main window not responding' in policy, 'Window states are not distinct')
report = read('MCST.Watchdog/StatusReport.cpp')
require('MAIN WINDOW CLASSIFICATION' in report and 'mcst::MainWindowStatusText(process)' in report,
        'Report does not expose PID/window classification')
print(f'Source/package checks passed ({checks} checks). Windows build/live validation still required.')

require("DynamicTrackerWindowLinked(snapshot, tabView)" in source, "Dynamic Tracker HWND gate missing")
require("1024ull * 1024ull * 1024ull, 1024" in source, "Expanded research budget missing")
require("REQUIRED RTTI IDENTITIES" in source, "Research RTTI diagnostics missing")
print(f"Total checks including staged validation: {checks}")

validation = read('MCST.TrackerBridgeHost/GuidedTrackerValidation.inl')
wizard = read('MCST.Watchdog/TrackerValidation.cpp')
protocol = read('MCST.Shared/MCBridgeProtocol.h')
for name in ['BeginTrackerValidation', 'ReadTrackerValidationStep', 'ConfirmTrackerValidationPage',
             'CommitTrackerValidation', 'EndTrackerValidation']:
    require(name in protocol and name in source, 'Missing guided validation command: '+name)
require('OpenTrackerValidation(hwnd, g_app.snapshot.processId)' in startup,
        'Test Tracker is not wired to the functional wizard')
learn = startup.split('void LearnMcVersion(HWND hwnd)',1)[1].split('void ShowRowMenu',1)[0]
require('CaptureTrackerResearchBundle' not in learn and 'RunGuidedTrackerTest(hwnd)' in learn,
        'Test Tracker still routes to passive dumps')
require('MCST_ISOLATED_TRACKER_TEST' not in validation and 'TEST_HOST_NO_LIVE' in validation,
        'Guided test unexpectedly requires an offline VM or lacks explicit test mode')
require('GetCurrentThreadId() != snapshot.trackerThreadId' in validation and
        'RunGuidedOnTrackerUi' in validation and 'work->action()' in source,
        'Private reads must execute on the selected Tracker UI thread')
require('DynamicTrackerWindowLinked(snapshot, session.tabView)' in validation,
        'Guided preflight is missing exact window linkage')
require('session.progress.CanCommit()' in validation and 'again.complete' in validation and
        'again.rows.size() != session.progress.rows[i]' in validation,
        'Profile save must require user confirmation and repeated complete reads')
require('result.scanned == result.capacity' in validation and 'kGuidedMaximumRows = 100000' in validation,
        'Incomplete table may be treated as complete')
require('candidate' not in wizard.lower() or 'ReadTrackerValidationStep' in wizard,
        'Wizard lacks native read stage')
require('CancelSynchronousIo' in wizard and 'std::thread' in wizard and 'MCST_TRACKER_VALIDATION_V1' in wizard,
        'Wizard needs cancellable background pipe requests and structured responses')
require('ConnectToProcess' in wizard and 'GetNamedPipeServerProcessId' in read('MCST.TrackerBridge/MCBridgeClient.cpp'),
        'Test session is not bound to a selected MC process')
require('ResearchBundle' not in wizard and 'ofstream' not in wizard,
        'Wizard must not create automatic research files')
print(f'Checks including guided validation: {checks}')

import hashlib
literal = re.search(r'return L"([0-9A-F]+)";', validation)
require(literal is not None and len(literal.group(1)) == 712,
        'Missing complete 356-byte current getter identity')
require(hashlib.sha256(bytes.fromhex(literal.group(1))).hexdigest() ==
        'fc9d62dd7e876f16af7d474b97a407a9a133a7099f6ea4027439ea245b257115',
        'Current getter differs from the supplied loaded-image evidence')
require('profile.mode == L"validated_current"' in source and
        'ReadValidatedTrackerSectionOnUi' in source and 'validated_current_ui' in validation,
        'Approved current-build reads must retain UI-thread dispatch')
require('priorEnabled == L"true"' in validation and 'GetPrivateProfileIntW' not in validation,
        'Boolean enabled values must not be parsed as integer INI values')
require('metadata read-back failed' in validation and 'PeekNamedPipe' in validation,
        'Commit must verify written metadata and check client cancellation')
require("$version = '1.22.89'" in read('Tools/Build-PortableRelease.ps1') and
        'MCST-Watchdog-1.22.89-Windows-x64' in read('.github/workflows/release.yml'),
        'Portable package/workflow version is stale')
print(f'Final source checks: {checks}')

for stage in ['page_pointer_unreadable','grid_pointer_null','grid_vtable_mismatch',
              'getter_pointer_mismatch','rows_1_unreadable','rows_2_unreadable',
              'mirrored_rows_mismatch','row_capacity_exceeded','getter_code_mismatch']:
    require(stage in validation, 'Missing precise anchor diagnostic: '+stage)
print(f'Diagnostic source checks: {checks}')

require('firstRow + 128u' in validation and 'started >= 50' in validation, 'Missing row-aligned UI yielding')
require('120000' in validation and '150000' in wizard and '560000' in wizard, 'Request timeout shorter than full table rechecks')
require('result.wireBytes += output->wireBytes' in validation and 'kGuidedMaximumText = 3 * 1024 * 1024' in validation, 'Missing aggregate escaped payload bound')
print(f'Capacity and chunk checks: {checks}')

ui_policy = read('MCST.Shared/TrackerValidationUiPolicy.h')
require('TrackerSaveProblem' in wizard and 'SetDlgItemTextW(w,kReason' in wizard, 'Save blockers are not visible')
require('RememberForm' in wizard and 'ShowForm' in wizard and 's.comparisons' in wizard, 'Page comparison forms are not retained')
require('ES_READONLY' in wizard and 'ValidationEscape(comparison.reference)' in wizard, 'Exact reference is still retyped through an edit control')
require('copyAttempts<8' in wizard and 'Copy failed' in wizard and 'Results copied' in wizard, 'Clipboard failures must be visible and retryable')
require('GetSaveFileNameW' in wizard and 'FlushFileBuffers' in wizard and 'written==bytes.size()' in wizard, 'Results file save is incomplete or unchecked')
require('Comdlg32.lib' in read('MCST.Watchdog/MCST.Watchdog.vcxproj'), 'Missing native save dialog linker dependency')
require('All four pages are empty' in ui_policy and 'reference cell mismatch' in validation, 'Missing empty-page or comparison diagnostics')
print(f'Confirmation and export checks: {checks}')

monthly = read('MCST.Watchdog/TradingPerformance.cpp')
require('{0x58, 0x68, 0x80, 0x78, 0x60}' in validation and '{12, 8, 6, 8, 22}' in validation, 'Position History is missing from guided pages')
require('tracker_position_history_page_offset' in validation and 'Profile.Guided-Tracker-History-' in validation and '{L"minimum_bridge_build", L"195"}' in validation, 'History profile is not isolated/version gated')
require('rank(left)>rank(right)' in source and 'Profile.Guided-Tracker-History-' in source, 'Four-page profile is not preferred over three-page profile')
require('GuidedRunPage(read,3,3' in validation and 'table.complete' in validation, 'Normal History read is not a complete chunk scan')
require('fields.size()==5' in wizard and '560000' in wizard and 'Position History' in wizard, 'Four-page UI/protocol wait is incomplete')
require('monthly_latest' in monthly and 'UPDATE monthly_latest' in monthly and 'INSERT OR IGNORE INTO monthly VALUES' in monthly, 'First/latest monthly snapshot persistence missing')
require('ParseReportedMoney' in monthly and 'AddReportedMoney' in monthly and 'PARTIAL TOTALS' in monthly, 'Currency-safe monthly results are incomplete')
require('GetSaveFileNameW' in monthly and 'No account snapshots' in monthly and 'missing data, not a zero result' in monthly, 'Missing monthly report export/no-data feedback')
print(f'History and monthly performance checks: {checks}')

chart = read('MCST.Watchdog/MonthlyChart.inl')
chart_policy = read('MCST.Shared/MonthlyChartPolicy.h')
require('MonthlyChartProc' in monthly and 'MCSTMonthlyPnlChart' in monthly and 'WM_LBUTTONDOWN' in chart, 'Monthly chart is not wired to the native window/click path')
require('MonthlyContributingEvents' in chart and 'detailReconciled' in chart and 'event->cents == 0' in chart_policy, 'Monthly detail must filter and reconcile contributing events')
require('ChartSeriesLabel' in chart and 'CBN_SELCHANGE' in monthly and 'series.currency' in chart, 'Chart account/currency series selector missing')
require('MonthlyYearCount' in chart and 'PreviousMonthlyYear' in monthly and 'NextMonthlyYear' in monthly, 'Calendar year chart paging missing')
require('bucket.HasValue()' in chart and 'bucket.Partial()' in chart and 'unknown currency' in chart, 'Missing-data/partial chart states missing')
require('HitMonthlyChart' in chart and 'LayoutMonthlyChart' in chart_policy and 'MonthlyChartBuckets' in chart_policy, 'Chart layout/hit-test model missing')
require("WHERE day>=? AND day<=?" in monthly and 'SQLite query parameter failed' in monthly, 'History chart query must bind date/account/profile filters')
require('Save current view...' in read('MCST.Watchdog/MonthlyPanel.inl') and 'Show diagnostic report' in chart and 'Return to trade table' in chart and 'Filters changed' in chart, 'Chart drill navigation/export/dirty-filter feedback missing')
print(f'Monthly chart and drill checks: {checks}')

main = read('MCST.Watchdog/main.cpp')
panel = read('MCST.Watchdog/MonthlyPanel.inl')
require('SetTradingPerformanceVisible' in main and 'HistoryTab::TradingPerformance' in main and 'OpenTradingPerformance' not in main, 'Performance must be an embedded tab')
require('WS_CHILD | WS_CLIPCHILDREN | WS_VSCROLL' in monthly and 'WS_OVERLAPPEDWINDOW' not in monthly, 'Performance panel must not be a top-level window')
require('MonthlyYearCaption' in chart and 'monthlyNumberFont' in chart, 'Prominent year heading missing')
require('LVS_OWNERDATA' in panel and 'LVN_GETDISPINFOW' in panel and 'MonthlyTableNotify' in monthly, 'Native event table missing')
require('LoadTradingPerformancePreferences' in panel and 'SaveTradingPerformancePreferences' in panel and 'TradingPerformance' in read('MCST.Watchdog/AppConfig.cpp'), 'Persistent performance selections missing')
require('ScrollMonthlyPanel' in monthly and 'monthlyContentHeight' in panel, 'Small-screen embedded panel scrolling missing')
print(f'Embedded performance source checks: {checks}')

entry = read('MCST.Shared/EntryValuePolicy.h')
require('quantity.magnitude * price.magnitude' in entry and 'std::numeric_limits' in entry and 'Unavailable' in entry, 'Entry value calculation or invalid/overflow handling is missing')
print(f'Entry value source checks: {checks}')


require('event->trade' in chart and 'L"Side"' in panel and 'contextRows' in monthly, 'Resolved Side/Entry context is not connected to the monthly view')
require('history_position_day' in monthly and 'MAX(p.day)' in monthly, 'Pre-range position context query/index missing')
require('ResolveHistoryTradeDetails' in chart_policy, 'History context resolution missing')
print(f'History direction/context source checks: {checks}')

require('Show all rows' in panel and 'kMonthlyShowAll' in monthly, 'Show all rows checkbox is not wired')
require('monthlyShowAllRows' in panel and 'MonthlyAllRowsTableHeight' in panel and 'FitMonthlyRows' in monthly, 'Row expansion and window fit are missing')
require('GetMonitorInfoW' in panel and 'SetWindowPos' in panel and 'ListView_GetItemRect' in panel, 'Fit must measure rows and respect monitor bounds')
require('show_all_rows' in read('MCST.Watchdog/TradingPerformancePreferences.inl') and 'EnsureBoolKey(path, L"TradingPerformance", L"show_all_rows"' in read('MCST.Watchdog/AppConfig.cpp'), 'Row display preference is not normalized and persistent')
print(f'All-row layout and persistence checks: {checks}')

require('SetBkMode(dc, OPAQUE)' in monthly and 'SetBkColor(dc, GetSysColor(COLOR_WINDOW))' in monthly and 'GetSysColorBrush(COLOR_WINDOW)' in monthly, 'Read-only report background must be opaque and consistent')
require('kMonthlyReturn' in monthly and 'SetMonthlyReportView(h, false)' in monthly and 'Return to trade table' in panel, 'Explicit return-to-table action is missing')
require('monthlyReportFont' in panel and 'ReportFontRole::Diagnostic' in panel and 'Consolas' in monthly, 'Report-specific readable font is missing')
print(f'Diagnostic rendering/return source checks: {checks}')

placement = read('MCST.Watchdog/ReportTabWindowPlacement.h')
require('g_reportWindowPlacement.Enter(hwnd)' in main and 'g_reportWindowPlacement.Leave(hwnd)' in main and 'leavingReport' in main, 'Report tab must capture and restore ordinary placement')
require('GetWindowPlacement' in placement and 'SetWindowPlacement' in placement and 'hasOriginal_' in placement, 'Window restoration must retain normal/maximized placement')
require('g_reportWindowPlacement.GetOriginal(placement) || GetWindowPlacement' in main, 'Shutdown must save normal placement rather than temporary report size')
print(f'Report tab window restoration checks: {checks}')

require('CalculateHistoryTabsLayout' in main and 'DrawHistorySeparator(dc, layout.separator)' in main and 'historyLayout.content' in main, 'Tab groove and report bounds must use shared geometry')
require('SignedMonthlyMoney(bucket.cents)' in chart and 'SetTextColor(dc, labelColor)' in chart, 'Bar labels must show signed, colored values')
print(f'Tab groove and colored chart label checks: {checks}')

# General performance tabs are independent of any particular strategy.
open_policy = (root / "MCST.Shared/OpenPerformancePolicy.h").read_text(encoding="utf-8-sig")
open_panel = (root / "MCST.Watchdog/OpenPerformance.inl").read_text(encoding="utf-8-sig")
orders_access = (root / "MCST.Watchdog/OrdersAccessibility.h").read_text(encoding="utf-8-sig")
require('L"Closed Positions"' in main and 'L"Open Positions"' in main and 'L"Performance History"' in main, "Open performance integration invariant")
require('SetOpenPerformanceVisible' in main and 'HandleOpenPerformanceMessage' in main, "Open performance integration invariant")
require('CollectOpenPerformance(performanceSnapshot, performanceOrders)' in main, "Open performance integration invariant")
require('ReadPerformanceOrders' in main and 'trackerCompatibilityProfile.find' in main, "Open performance integration invariant")
require('Protocol' not in orders_access and 'GetCurrentPatternAs' in orders_access, "Open performance integration invariant")
require('first != second' in orders_access and 'GetTickCount64() >= deadline' in orders_access, "Open performance integration invariant")
require('rows > 2000' in orders_access and 'matches != 1' in orders_access, "Open performance integration invariant")
require('current.Complete()' in open_panel and 'performance_samples' in open_panel, "Open performance integration invariant")
require('position.quantity' in open_policy and 'pointValue' in open_policy and 'ocoGroups' in open_policy, "Open performance integration invariant")
require('Price/P&L currency mismatch' in open_policy and 'Duplicate position key' in open_policy, "Open performance integration invariant")
require('CreateHatchBrush' in open_panel and 'RGB(225, 229, 235)' in open_panel, "Open performance integration invariant")
history_panel=read('MCST.Watchdog/HistoryPanel.inl')
printing=read('MCST.Watchdog/PerformancePrinting.inl')
require(all('CreateReportFont' in p and 'ReportCardValueFont' in p for p in (panel,open_panel,history_panel)), 'Report typography must be shared')
require('ReadOpenHistory(db,openHistoryScope,from,end,forceHistory)' in open_panel and 'ReadHistoryInputs(db,scope,from,to)' in history_panel and 'BuildPerformanceHistory' in monthly, 'Both history views must use the shared scoped input and calculation')
require('HistoryTrace(period,series' in open_panel and 'HistoryTrace(period,series' in printing and 'HistoryTrace(period,j' in history_panel and 'openSamples' not in open_panel+printing, 'Open screen/print and History must share trace and calculated history')
require('ResolveHistoryScope(openChoices,PreferredHistoryScope(prefs))' in open_panel and 'ActiveHistoryPreferences()' in open_panel and 'ResolveHistoryScope(choices,prior)' in history_panel, 'Linked history uses the same scope resolution and preferences')
require('history_period_v2' in read('MCST.Watchdog/TradingPerformancePreferences.inl') and 'openPreferences.period==3?HistoryNextMonth(from)' in open_panel, 'Linked history uses full selected month and an upgrade-safe preference')
require('openPreferences.period==1||openPreferences.period==3' in open_panel and 'sharedHistorySelection=p' in history_panel, 'Both calendar-month modes must share in-process scope, including a failed INI write')
require('ReadSharedMonthlyHistory(db,scope,first,nullptr,forceMonthRefresh)' in monthly and 'ReadSharedMonthlyHistory(db,scope,monthFrom,&inputs,true)' in history_panel and 'sharedHistoryMonth.revision==historyStorageRevision' in monthly, 'Both charts must use the same canonical monthly snapshot and invalidate after collection')
require('NormalizeHistoryMoney(inputs.closed)' in monthly and 'NormalizeHistoryMoney(chartRows)' in monthly and 'NormalizeHistoryMoney(history)' in open_panel and 'NormalizeHistoryMoney(rows,false)' in open_panel, 'Native money interpretation must be consistent without rewriting raw event keys')
require('foreignOnly' in read('MCST.Shared/PerformanceHistoryPolicy.h') and 'HistoryForeignNote' in open_panel and 'HistoryForeignNote' in history_panel, 'Foreign-only realized history must not be presented as a zero full-account result')
require('ReportHistoryAxis(period,3,openHistoryPeak,openHistoryDrawdown)' in open_panel and 'ReportHistoryAxis(period,3,HistoryCurveVisible(h,3),HistoryCurveVisible(h,4))' in history_panel, 'Linked charts use identical optional-curve axis policy')
require('mcst::EstimateBridgeStops(view,convertedTerms)' in read('MCST.Watchdog/StrategyStopLogs.inl') and 'const auto view = BuildOpenViewWithLogs(snapshot, orders, terms, series)' in open_panel, 'Stored and live stop estimates must share their calculation')
print("Open/Closed performance wiring, read-only enrichment and conservative calculation checks passed (11 groups).")
print(f"Final performance source/package checks: {checks}")

# Research dispatch stays behind the Developer-only command gate.
research_main=(root / 'MCST.Watchdog/main.cpp').read_text(encoding='utf-8-sig')
research_start=research_main.index('case kButtonTrackerResearch:', research_main.index('case WM_COMMAND:'))
research_dispatch=research_main.index('// Collect a Bridge reference')
assert 'Collect a Bridge reference' not in research_main[research_start:research_main.index('case kButtonPositionCurrencyResearch:', research_start)]
assert research_dispatch > research_main.index('case kButtonLearnMcVersion:', research_start)
scan=read('MCST.Watchdog/InstrumentScan.h')
dispatch=research_main[research_dispatch:research_main.index('case kButtonPositionCurrencyResearch:', research_dispatch)]
assert 'instrument_scan::start' in dispatch and 'powershell' not in (dispatch+scan).lower()
assert all(x in scan for x in [r'C:\\MCExtras\\InstrumentResearch','ReadTrackerStatusSnapshot','EnumChildWindows','ReadPerformanceOrders','SUMMARY.txt'])
print('Native Instrument Scan dispatch and directory checks passed.')

# Independent ECB service: active Watchdog/PL paths must not queue MC currency work.
fx=read('MCST.Watchdog/ReportingFx.inl')
reader=read('MCST.TrackerBridge/TrackerBridgeReader.cpp')
host=read('MCST.TrackerBridgeHost/PowerLanguage/MCST_Tracker_Bridge_Host.txt')
stop_logs=read('MCST.Watchdog/StrategyStopLogs.inl')
require('QueueCurrencyRate' not in fx+reader and 'QueueHistoricalCurrencyRate' not in fx+reader, 'Reporting must not request MC FX')
require('convert_currency' not in host.lower() and 'ClaimCurrencyRequest' not in host, 'Host must remain metadata-only')
require('automaticRates' not in stop_logs and 'LookupReportingRate' in stop_logs, 'Stop report must use ECB lookup')
require('FetchEcbXml' in fx and 'std::thread' in fx and 'std::chrono::minutes(30)' in fx, 'Independent FX worker missing')
require('StartReportingFxService()' in startup and 'StopReportingFxService()' in startup, 'FX worker lifecycle missing')
require('ecb_reference_v1' in fx and 'ecb_valuation_v1' in fx and 'INSERT OR IGNORE INTO reporting_fx_v1' not in fx, 'Legacy/cache persistence separation')
print('Independent ECB source checks passed.')

# Research must be a terminal, non-authorizing path for unknown fingerprints.
research = source[source.index('    std::wstring DescribeUnknownTrackerBuild('):source.index('    void CacheDynamicTrackerProfile(')]
require('ResolveRttiVtables' in research and 'TrackerGetterCodeIdentity' in research, 'Missing passive RTTI and code evidence')
require('MCBridge_Call' not in research and 'WritePrivateProfile' not in research and 'RememberTrackerGetterWitness' not in research, 'Research may not execute getters or write authorization')
require('DescribeUnknownTrackerBuild(snapshot)' in validation and validation.index('DescribeUnknownTrackerBuild(snapshot)') < validation.index('session.progress.active = true'), 'Unknown build path must return before session activation')
require('s.researchOnly=ok&&!active' in wizard and '!s.researchOnly' in wizard, 'Research-only UI gate missing')
count_research = source[source.index('    bool Research30625CountCode('):source.index('    void CacheDynamicTrackerProfile(')]
require('0x13CEC0' in count_research and '0x13CFC0' in count_research and '0x18D0D0' in count_research,
        'New build count method code identities missing')
require('grid+0xD20' not in count_research and 'grid + 0xD20' not in count_research and 'grid+0xD24' not in count_research,
        'Research must not access the old out-of-allocation counts')
require('Research30625ReadCounts(grid, a) && Research30625ReadCounts(grid, b) && a == b' in count_research,
        'Count report must require repeated stable samples')
require('MCBridge_Call' not in count_research and 'WritePrivateProfile' not in count_research, 'Count research must remain passive')
require('GetTickCount64() - started >= 200' in count_research, 'Tree iteration must be bounded by elapsed time')
print(f'Compatibility research source checks passed; total {checks}')

access = read('Tools/Read-TrackerAccessibility.ps1')
msaa = read('Tools/TrackerAccessibilityMsaa.cs')
for token in ['GridPattern','TablePattern','GridItemPattern','coordinate_or_grid_unverified','STABLE_COMPLETE_PROVIDER_CANDIDATE','PROVIDER_ZERO_UNCONFIRMED','worker_timeout','WaitForExit','production_authorized=$false',"actual_rows='UNKNOWN'"]:
    require(token in access, 'Missing bounded read-only accessibility evidence: '+token)
for forbidden in ['.Invoke(', '.Toggle(', '.Realize(', '.Select(', '.Scroll(', '.SetValue(', 'SendKeys', 'WriteProcessMemory']:
    require(forbidden not in access and forbidden not in msaa, 'Accessibility probe contains state-changing operation: '+forbidden)
require('AccessibleObjectFromWindow' in msaa and 'AccessibleChildren' in msaa, 'MSAA read-only probe missing')
require('HMACSHA256' in access and 'HMACSHA256' in msaa, 'Redaction tokens missing')
require('Read-TrackerAccessibility.ps1' in read('Tools/Build-PortableRelease.ps1') and 'TrackerAccessibilityMsaa.cs' in read('Tools/Build-PortableRelease.ps1'), 'Portable research tool missing')
print(f'Checks including explicit compatibility and accessibility research guards: {checks}')

require('MC 17.0.30625.400 requires the dedicated exact mapped reader' in source and 'Unknown build: no production native discovery' in production and 'PrepareVerifiedMappedTrackerProfile(snapshot)' in production,
        'Unknown native Tracker may be activated')
require('mcst::MayReadExternalTracker(' in source and 'L"user_approved"' in source,
        'New external Tracker requires explicit approval and code witness')
print(f'Checks including explicit native Tracker compatibility gate: {checks}')

# Retired experimental PL transport. A no-op export keeps old study imports
# from failing, but no telemetry files, signals, menu or data path is active.
require('MCBridge_PL_Frame(int,const char*,int,const char*){return -1;}' in source, 'Retired telemetry ABI must be inert')
require('PLTelemetry' not in startup and 'plview::Show' not in startup, 'Telemetry UI removed')
require('PLTelemetryWriter.inl' not in source and 'PLTelemetry' not in read('Tools/Build-PortableRelease.ps1'), 'Telemetry excluded from runtime and packaging')
# Native relayout automatic research and restricted explicit current-image trial.
native_layout=read('MCST.Shared/NativeLayoutDiscovery.h')
native_patterns=read('MCST.Shared/NativeDiscoveryPatterns.h')
guided_native=read('MCST.TrackerBridgeHost/GuidedTrackerValidation.inl')
atr=read('MCST.Watchdog/AutoTradingReader.cpp')
require('DiscoverTracker' in native_layout and 'DiscoverChart' in native_layout and 'SetterDisplacement' in native_layout and 'Rtti' in native_layout,'Generic PE/RTTI matching')
require('r.rows1!=U32(r.store.code,45)' in native_layout and 'r.rows1!=U32(r.reset.code,331)' in native_layout and 'r.rows2!=r.rows1+4' in native_layout,'Three independent row-field shape checks')
require('CellGetterPattern' in native_patterns and 'ResetRowsPattern' in native_patterns and '??' in native_patterns,'Operand-masked shapes')
require('AutomaticTrackerLayout(snapshot)' in source and 'AutomaticTrackerLiveWitness' in source and 'mapped_capacity_1' in source,'Automatic Tracker discovery loaded evidence and raw capacities')
require('AutomaticChartLayout(*charting,peTimestamp)' in atr and 'AutomaticChartLiveWitness' in atr and 'CollectTargetedResearchCandidate' in atr,'Automatic chart candidate plus targeted controlled research')
require('0x1A8' in atr and 'object.bytes.assign(kDynamicPrefixSize,0xff)' in atr,'Bounded targeted object read retains only candidate byte')
require('TEST_HOST_NO_LIVE_MAPPED_TRIAL' in guided_native and 'if(session.researchTrial)return fail' in guided_native,'New trial explicit and cannot save')
require('Research30625ProviderCode(snapshot)' in guided_native and 'mapped_research_trial' in guided_native and 'Orders anchors or mapped capacity' in guided_native,'Guarded trial checks exact provider and Orders sample')
trial_ui=read('MCST.Watchdog/TrackerValidation.cpp')
require('Guarded paper trial' in trial_ui and 'RECHECK_MAPPED_CANDIDATE' in trial_ui and 'if(!CandidateReady(*s))return 0;' in trial_ui,'Explicit user trial and candidate recheck gate')
require('ORDERS_FULL' in guided_native and 'GuidedRunPage(session,4,full?3u:2u' in guided_native and 'Orders grid aliases another page' in guided_native,'Chunked full Orders read uses exact mapped anchors')
require('first.populatedSlots==second.populatedSlots&&first.rows==second.rows' in guided_native and 'production_authorized=false; profile_written=false' in guided_native,'Repeat receipt checks every cell; no production profile')
require('output->coordinateWitness==result.coordinateWitness' in guided_native,'Mapped coordinate witness checked across chunks')
require('id==kTrial&&!pid' in trial_ui,'Guarded trial requires an explicitly selected process')

require('basePrimary' in native_layout and 'baseAliases' in native_layout and 'wrapper==13' in atr and 'base==13' in atr,'Two independently exact runtime types, never mixed aliases')
require('wrapper primary hits=' in atr and 'best rejected alias count=' in atr and 'PID ' in atr,'Per-process candidate diagnostic')
require('g_dynamicResearchPid' in atr and 'selectedPid?finalIds.count(selectedPid)!=0:finalIds==processIds' in atr,'Explicit scope and stable process set')
require('Baseline candidate counts differ' in atr and 'No profile authorized. Do not toggle.' in atr,'Baseline independent count gate plus saved rejection')
require('now.exactKind!=object.exactKind' in atr and 'f->exactKind!=old.exactKind' in atr,'Exact kind continuity')
require('Isolated test PID (0 = all)' in startup and 'StartAutoTradingResearchSession(path,diagnostic,pid,on,off)' in startup,'Explicit PID research UI')
require('CountVerifiedMappedStrategies' in atr and 'strictVerifiedPopulation' in atr and 'ev.aliasHits!=12*(ev.wrapperObjects+ev.baseObjects)' in atr,'Exact complete AutoTrading population guard')
require('mapped_verified_current' in source and 'PrepareVerifiedMappedTrackerProfile' in source and 'ReadMappedCurrentTrackerSectionOnUi' in guided_native,'Verified mapped normal read dispatch')
require('mapped_page_type_changed' in guided_native and 'mapped_capacity_outside_verified_bounds' in guided_native and 'Mapped page column schema changed' in guided_native,'Mapped types/capacity/schema guarded')
require('ReadMappedCurrentOrderStops' in guided_native and 'ORDERS198 ' in guided_native and 'row[col-1]' in guided_native,'Full native Orders read and known stop-row mapping')
require('row.resize(12)' in guided_native and 'bounded newest monitoring window' in guided_native,'Wire-compatible Accounts and bounded Logs')
require('Remaining native calls withheld' in source or 'remaining native calls withheld for this refresh' in source,'No repeat mapped native calls after failed section')
require('processSet==g_cachedProcessSet' in atr and 'finalSet!=processSet' in atr,'Process-set-sensitive AutoTrading cache')
print(f'Adaptive native layout discovery, verified normal read and paper-trial checks: {checks}')
