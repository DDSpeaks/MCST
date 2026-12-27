[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][ValidateRange(1,2147483647)][int]$TrackerProcessId,
    [string]$OutputPath = '',
    [ValidateRange(10,120)][int]$TimeoutSeconds = 50,
    [switch]$Worker,
    [string]$Stage = '',
    [string]$SessionKey = '',
    [string]$WorkerOutput = ''
)
# Research only, in a paper/disconnected test instance. No UI actions, native
# private getters, message injection, MC configuration changes or profile writes.
$ErrorActionPreference = 'Stop'
$script:pages = @('Accounts','Open Positions','Recent Logs','Position History')
$script:headers = @('Profile','Account','Balance','Equity','Open P/L','Last Update','Realized P/L',
    'Instrument','Position','Quantity','Average Price','Date/Time','Category','Strategy','Message',
    'Entry Date/Time','Exit Date/Time','Entry Price','Exit Price','Profit/Loss','Commission',
    'Symbol','Side','Status','Price','Net Profit','Closed P/L','Currency','Source','Open Time','Close Time',
    'Time','Date','Broker','P/L','Profit','Loss','Position Type','Order Type','Filled Quantity','Remaining Quantity')
$script:paperNumeric = @('Quantity','Average Price','Price','Entry Price','Exit Price','Filled Quantity','Remaining Quantity')
function UtcNow { [DateTime]::UtcNow.ToString('o') }
function SafeError($record) {
    $ex=$record.Exception
    $message=$ex.Message
    $known=@('not_same_process','coordinate_or_grid_unverified','identity_unavailable','no_value_or_name','no_value',
        'grid_identity_unavailable','GridPattern_unavailable','provider_dimensions_invalid_or_over_budget','cell_text_over_budget',
        'PID is not a MultiCharts executable')
    $reason=if ($known -contains $message) {$message} else {$ex.GetType().Name}
    $compiler=@([regex]::Matches([string]$message,'\bCS[0-9]{4}\b') | ForEach-Object {$_.Value} | Sort-Object -Unique)
    return [ordered]@{reason=$reason;hresult=('0x{0:X8}' -f $ex.HResult);compiler_codes=$compiler;script_line=$record.InvocationInfo.ScriptLineNumber}
}
function SafeLabel([string]$value) {
    if ($script:headers -contains $value -or $script:pages -contains $value -or $value -eq 'Positions History') { return $value }
    if ([string]::IsNullOrWhiteSpace($value)) { return 'EMPTY' }
    return 'UNRECOGNIZED_OR_REDACTED'
}
function Token([string]$value) {
    if ([string]::IsNullOrEmpty($value)) { return 'EMPTY' }
    if ($value.Length -gt 4096) { return 'OVER_BUDGET' }
    $h = New-Object System.Security.Cryptography.HMACSHA256
    try {
        $h.Key = [Convert]::FromBase64String($SessionKey)
        # Session-local pseudonyms; key not stored in report.
        return ([BitConverter]::ToString($h.ComputeHash([Text.Encoding]::UTF8.GetBytes($value)))).Replace('-','').Substring(0,24)
    } finally { $h.Dispose() }
}
function Identity($e) {
    try { return (($e.GetRuntimeId() | ForEach-Object { [string]$_ }) -join '.') } catch { return '' }
}
function Pattern($e,$id) {
    $p = $null
    if ($e.TryGetCurrentPattern($id,[ref]$p)) { return $p }
    return $null
}
function ReadCell($grid,$rootId,[int]$row,[int]$col,[string]$header) {
    try {
        $cell = $grid.GetItem($row,$col)
        if ($null -eq $cell -or $cell.Current.ProcessId -ne $TrackerProcessId) { throw 'not_same_process' }
        $i = Pattern $cell ([System.Windows.Automation.GridItemPattern]::Pattern)
        if ($null -eq $i -or $i.Current.Row -ne $row -or $i.Current.Column -ne $col -or
            $i.Current.RowSpan -ne 1 -or $i.Current.ColumnSpan -ne 1 -or
            (Identity $i.Current.ContainingGrid) -ne $rootId) { throw 'coordinate_or_grid_unverified' }
        $id = Identity $cell
        if (!$id) { throw 'identity_unavailable' }
        $vp = Pattern $cell ([System.Windows.Automation.ValuePattern]::Pattern)
        $source = 'ValuePattern'
        if ($null -ne $vp) { $value = $vp.Current.Value }
        else {
            $source = 'NameProperty'
            $value = $cell.GetCurrentPropertyValue([System.Windows.Automation.AutomationElement]::NameProperty,$true)
            if ([object]::ReferenceEquals($value,[System.Windows.Automation.AutomationElement]::NotSupported)) { throw 'no_value_or_name' }
        }
        if ($null -eq $value) { throw 'no_value' }
        $text = [string]$value
        if ($text.Length -gt 4096) { throw 'cell_text_over_budget' }
        $safe = if ($script:paperNumeric -contains $header -and $text -match '^[-+]?[0-9][0-9., ]{0,30}$') { $text } else { $null }
        return [ordered]@{row=$row;column=$col;status='READ';id=$id;source=$source;
            offscreen=[bool]$cell.Current.IsOffscreen;token=(Token $text);paper_numeric=$safe}
    } catch {
        # No raw exception messages: they may contain user data.
        return [ordered]@{row=$row;column=$col;status='UNKNOWN';error=(SafeError $_)}
    }
}
function ProbeGrid($element) {
    $result = [ordered]@{source='UIA GridPattern/TablePattern';actual_rows='UNKNOWN';state='UNKNOWN';id=(Identity $element);
        headers=@();samples=@();provider_rows=$null;provider_columns=$null;errors=@();complete_candidate=$false}
    try {
        if (!$result.id) { throw 'grid_identity_unavailable' }
        $grid = Pattern $element ([System.Windows.Automation.GridPattern]::Pattern)
        if ($null -eq $grid) { throw 'GridPattern_unavailable' }
        $nr = $grid.Current.RowCount; $nc = $grid.Current.ColumnCount
        $result.provider_rows=$nr; $result.provider_columns=$nc
        if ($nr -lt 0 -or $nr -gt 100000 -or $nc -lt 1 -or $nc -gt 64) { throw 'provider_dimensions_invalid_or_over_budget' }
        $table = Pattern $element ([System.Windows.Automation.TablePattern]::Pattern)
        if ($null -ne $table) {
            foreach ($h in $table.Current.GetColumnHeaders()) { $result.headers += (SafeLabel $h.Current.Name) }
        }
        if ($result.headers.Count -ne $nc) { $result.errors += 'header_count_unverified' }
        $result.header_tokens = @()
        if ($null -ne $table) {
            foreach ($h in $table.Current.GetColumnHeaders()) { $result.header_tokens += (Token $h.Current.Name) }
        }
        $full = ($nr -le 128 -and ([long]$nr*$nc) -le 512)
        $rows = @()
        if ($nr -gt 0) {
            if ($full) { $rows = @(0..($nr-1)) }
            else { $rows = @(0, [int][Math]::Floor(($nr-1)/2), ($nr-1) | Sort-Object -Unique) }
        }
        $columns = if ($nc -le 32 -or $full) { @(0..($nc-1)) } else { @(0..7)+@($nc-1) }
        $seen = @{}; $rowTokens=@(); $fail=0; $alias=0
        foreach ($r in $rows) {
            $tokens=@()
            foreach ($c in $columns) {
                $label = if ($c -lt $result.headers.Count) { $result.headers[$c] } else { '' }
                $cell = ReadCell $grid $result.id $r $c $label
                $result.samples += $cell
                if ($cell.status -ne 'READ') { $fail++; continue }
                if ($seen.ContainsKey($cell.id)) { $alias++ } else { $seen[$cell.id]=$true }
                $tokens += $cell.token
            }
            if ($tokens.Count -eq $columns.Count) { $rowTokens += ($tokens -join ':') }
        }
        $result.unknown_cells=$fail; $result.reused_cell_ids=$alias
        $result.duplicate_sample_rows = $rowTokens.Count - @($rowTokens | Sort-Object -Unique).Count
        # Re-read all included cells and dimensions. Never promote this to actual row count:
        # hidden, header, placeholder and virtualized rows depend on the provider.
        $changed = 0
        foreach ($before in $result.samples) {
            if ($before.status -ne 'READ') { continue }
            $again = ReadCell $grid $result.id $before.row $before.column ''
            if ($again.status -ne 'READ' -or $again.id -ne $before.id -or $again.token -ne $before.token) { $changed++ }
        }
        $result.changed_cells=$changed
        $result.dimensions_stable=($grid.Current.RowCount -eq $nr -and $grid.Current.ColumnCount -eq $nc -and
            (Identity $element) -eq $result.id -and !$element.Current.IsOffscreen)
        $result.headers_stable=$false
        if ($null -ne $table) {
            $againHeaders=@(foreach($h in $table.Current.GetColumnHeaders()){ Token $h.Current.Name })
            $result.headers_stable=($againHeaders.Count -eq $nc -and ($againHeaders -join ':') -eq ($result.header_tokens -join ':'))
        }
        $result.complete_candidate=($full -and $result.dimensions_stable -and $result.headers_stable -and
            $fail -eq 0 -and $alias -eq 0 -and $changed -eq 0 -and $result.samples.Count -eq ([long]$nr*$nc))
        $result.state=if ($result.complete_candidate) { 'STABLE_COMPLETE_PROVIDER_CANDIDATE' } else { 'SAMPLED_OR_UNSTABLE' }
        if ($nr -eq 0) { $result.state='PROVIDER_ZERO_UNCONFIRMED' }
    } catch { $result.errors+=@('grid_read_failed',(SafeError $_)) }
    return $result
}
function ProcessEvidence {
    $pr=Get-Process -Id $TrackerProcessId -ErrorAction Stop
    if ($pr.ProcessName -notmatch '^MultiCharts(64)?$') { throw 'PID is not a MultiCharts executable' }
    $m=@()
    foreach ($module in $pr.Modules) {
        if ($module.ModuleName -notmatch '^(ATOnPTracker|Charting|MCST-TrackerBridge|MCTrackerBridge)\.dll$') { continue }
        try {
            $stream=[IO.File]::Open($module.FileName,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::ReadWrite)
            $br=New-Object IO.BinaryReader($stream)
            try {
                $stream.Position=60; $pe=$br.ReadUInt32(); $stream.Position=$pe+8; $ts=$br.ReadUInt32()
                $stream.Position=$pe+24+56; $size=$br.ReadUInt32()
            } finally { $br.Dispose() }
            $m+=@([ordered]@{module=$module.ModuleName;pe_timestamp=('0x{0:X8}' -f $ts);image_size=$size;
                loaded_size=$module.ModuleMemorySize;file_version=$module.FileVersionInfo.FileVersion})
        } catch { $m+=@([ordered]@{module=$module.ModuleName;error='identity_unavailable'}) }
    }
    return [ordered]@{pid=$TrackerProcessId;name=$pr.ProcessName;start_utc=$pr.StartTime.ToUniversalTime().ToString('o');
        mc_version=$pr.MainModule.FileVersionInfo.FileVersion;modules=$m}
}
# Save incomplete evidence atomically before expensive provider calls. If the
# child is terminated, the parent can retain the last complete checkpoint.
function Checkpoint($report) {
    if (!$WorkerOutput) { return }
    $report.checkpoint_utc=UtcNow
    $pending=$WorkerOutput+'.partial'
    $report | ConvertTo-Json -Depth 14 | Set-Content -LiteralPath $pending -Encoding UTF8
    Move-Item -LiteralPath $pending -Destination $WorkerOutput -Force
}
function CaptureWorker {
    $started=UtcNow
    $watch=[Diagnostics.Stopwatch]::StartNew()
    $report=[ordered]@{source='Windows UI Automation and MSAA';version='1.22.89 / V210';stage=$Stage;started_utc=$started;
        status='UNKNOWN';actual_rows='UNKNOWN';production_authorized=$false;windows=0;nodes=0;tree_truncated=$false;
        root_matches=0;selected_tabs=@();grids=@();msaa=@();controls=@{};container_patterns=@();visible_headers=@();tree_samples=@();errors=@()}
    try {
        $report.process=ProcessEvidence
        Checkpoint $report
        $win32=@()
        $msaaAvailable=$false
        try {
            Add-Type -AssemblyName Accessibility
            Add-Type -Path (Join-Path $PSScriptRoot 'TrackerAccessibilityMsaa.cs') -ReferencedAssemblies @('System.dll',[Accessibility.IAccessible].Assembly.Location)
            $msaaAvailable=$true
            $win32=@([McstTrackerMsaa]::FindTrackerWindows([uint32]$TrackerProcessId))
            $report.win32_tracker_matches=$win32.Count
        } catch { $report.errors+=@('MSAA_or_HWND_discovery_unavailable',(SafeError $_)) }
        Checkpoint $report
        Add-Type -AssemblyName UIAutomationClient,UIAutomationTypes
        $desktop=[System.Windows.Automation.AutomationElement]::RootElement
        $condition=New-Object System.Windows.Automation.PropertyCondition([System.Windows.Automation.AutomationElement]::ProcessIdProperty,$TrackerProcessId)
        $windows=$desktop.FindAll([System.Windows.Automation.TreeScope]::Children,$condition)
        $report.windows=$windows.Count
        $walker=[System.Windows.Automation.TreeWalker]::RawViewWalker
        $q=New-Object 'System.Collections.Generic.Queue[object]'
        foreach ($w in $windows) { $q.Enqueue(@($w,0)) }
        $roots=@()
        if ($win32.Count -eq 1) {
            try {
                $winRoot=[System.Windows.Automation.AutomationElement]::FromHandle($win32[0])
                if ($null -ne $winRoot -and $winRoot.Current.ProcessId -eq $TrackerProcessId -and !$winRoot.Current.IsOffscreen) {
                    $roots=@($winRoot); $report.root_source='Win32 caption + UIA HWND';$q.Clear()
                }
            } catch { $report.errors+=@('UIA_FromHandle_failed') }
        }
        if ($win32.Count -gt 1) { $q.Clear(); $report.errors+=@('HWND_ambiguous') }
        while ($q.Count -gt 0 -and $report.nodes -lt 900) {
            $entry=$q.Dequeue(); $e=$entry[0]; $depth=[int]$entry[1]; $report.nodes++
            try {
                if ($e.Current.ProcessId -ne $TrackerProcessId) { continue }
                if ($e.Current.Name -match '(?i)^\s*Order\s+(and|&)\s+Position\s+Tracker\b' -and !$e.Current.IsOffscreen) {
                    $roots+=@($e); $report.root_source='UIA name tree';continue
                }
                if ($depth -ge 10) { $report.tree_truncated=$true; continue }
                $child=$walker.GetFirstChild($e)
                for ($i=0; $null -ne $child -and $i -lt 100; $i++) {
                    if ($q.Count -ge 900) { $report.tree_truncated=$true; break }
                    $q.Enqueue(@($child,($depth+1))); $child=$walker.GetNextSibling($child)
                }
                if ($null -ne $child) { $report.tree_truncated=$true }
            } catch { $report.errors+=@('tree_node_unavailable') }
        }
        if ($q.Count -gt 0) { $report.tree_truncated=$true }
        $report.root_matches=$roots.Count
        Checkpoint $report
        if ($roots.Count -ne 1) { $report.errors+=@('tracker_window_not_unique_or_not_visible') }
        else {
            $root=$roots[0];$report.tracker_id=Identity $root;$report.tracker_hwnd=$root.Current.NativeWindowHandle
            $todo=New-Object 'System.Collections.Generic.Queue[object]'; $todo.Enqueue(@($root,0))
            $count=0; $tabRefs=@()
            while ($todo.Count -gt 0 -and $count -lt 1400) {
                $entry=$todo.Dequeue();$e=$entry[0];$depth=[int]$entry[1];$count++
                try {
                    if ($e.Current.ProcessId -ne $TrackerProcessId) { continue }
                    $cur=$e.Current
                    $type=$cur.ControlType.ProgrammaticName
                    if (!$report.controls.ContainsKey($type)) { $report.controls[$type]=0 }
                    $report.controls[$type]++
                    if (!$cur.IsOffscreen -and $type -in @('ControlType.Table','ControlType.DataGrid','ControlType.List','ControlType.Custom','ControlType.Pane') -and $report.container_patterns.Count -lt 50) {
                        $report.container_patterns+=@([ordered]@{type=$type;id=(Identity $e);patterns=@($e.GetSupportedPatterns() | ForEach-Object {$_.ProgrammaticName})})
                    }
                    if (!$cur.IsOffscreen -and $type -eq 'ControlType.HeaderItem' -and $report.visible_headers.Count -lt 64) {
                        $report.visible_headers+=@([ordered]@{name=(SafeLabel $cur.Name);token=(Token $cur.Name)})
                    }
                    if (!$cur.IsOffscreen -and $type -in @('ControlType.DataItem','ControlType.ListItem') -and $report.tree_samples.Count -lt 128) {
                        $report.tree_samples+=@([ordered]@{type=$type;id=(Identity $e);name_token=(Token $cur.Name)})
                    }
                    if ($cur.ControlType -eq [System.Windows.Automation.ControlType]::TabItem) {
                        $selection=Pattern $e ([System.Windows.Automation.SelectionItemPattern]::Pattern)
                        if ($null -ne $selection) { $tabRefs+=@($e); if ($selection.Current.IsSelected) { $report.selected_tabs+=@(SafeLabel $cur.Name) } }
                    }
                    $gp=Pattern $e ([System.Windows.Automation.GridPattern]::Pattern)
                    if ($null -ne $gp -and !$cur.IsOffscreen -and $report.grids.Count -lt 8) {
                        $report.pending_grid=(Identity $e); Checkpoint $report
                        $report.grids+=@(ProbeGrid $e); $report.pending_grid=$null; Checkpoint $report
                    }
                    if ($depth -ge 12) { $report.tree_truncated=$true; continue }
                    $child=$walker.GetFirstChild($e)
                    for ($i=0; $null -ne $child -and $i -lt 150; $i++) {
                        if ($todo.Count -ge 1400) { $report.tree_truncated=$true; break }
                        $todo.Enqueue(@($child,($depth+1)));$child=$walker.GetNextSibling($child)
                    }
                    if ($null -ne $child) { $report.tree_truncated=$true }
                } catch { $report.errors+=@('tracker_node_unavailable') }
            }
            if ($todo.Count -gt 0) { $report.tree_truncated=$true }
            $report.tracker_nodes=$count
            $report.selected_tabs_after=@()
            foreach ($tab in $tabRefs) {
                try { $sel=Pattern $tab ([System.Windows.Automation.SelectionItemPattern]::Pattern)
                    if ($null -ne $sel -and $sel.Current.IsSelected) { $report.selected_tabs_after+=@(SafeLabel $tab.Current.Name) }
                } catch { $report.errors+=@('tab_selection_unavailable') }
            }
            $report.tab_selection_stable=(($report.selected_tabs -join '|') -eq ($report.selected_tabs_after -join '|'))
            Checkpoint $report
            $report.status='RESEARCH_CANDIDATES_ONLY'
        }
        # MSAA can still provide structural evidence even when Custom UI has no UIA tree.
        $msaaHwnd=if ($win32.Count -eq 1) {$win32[0]} elseif ($win32.Count -eq 0 -and $roots.Count -eq 1 -and $report.tracker_hwnd -ne 0) {[IntPtr]$report.tracker_hwnd} else {[IntPtr]::Zero}
        if ($msaaAvailable -and $msaaHwnd -ne [IntPtr]::Zero) {
            try {
                $report.msaa=@([McstTrackerMsaa]::Probe($msaaHwnd,[uint32]$TrackerProcessId,$SessionKey))
            } catch { $report.errors+=@('MSAA_probe_unavailable',(SafeError $_)) }
        } else { $report.errors+=@('MSAA_no_unique_tracker_HWND') }
        $report.end_process=ProcessEvidence
        if ($report.process.start_utc -ne $report.end_process.start_utc) { $report.status='UNKNOWN';$report.errors+=@('process_restarted') }
    } catch { $report.errors+=@('capture_failed',(SafeError $_)) }
    $report.finished_utc=UtcNow;$report.elapsed_ms=$watch.ElapsedMilliseconds
    return $report
}
if ($Worker) {
    if (!$WorkerOutput -or !$SessionKey) { throw 'Worker output and session key required' }
    $result=CaptureWorker
    Checkpoint $result
    exit 0
}
if ($PSVersionTable.PSEdition -ne 'Desktop' -or ![Environment]::Is64BitProcess) { throw 'Run 64-bit Windows PowerShell 5.1 (powershell.exe).' }
Write-Host 'Tracker research ONLY: use an isolated paper/disconnected MC, never a live trading instance.'
if ((Read-Host 'Type PAPER to confirm') -cne 'PAPER') { throw 'Cancelled: no read performed' }
# Fail early on stale PID (the previous 1.22.83 report failed in Get-Process).
# Never silently switch to another MC instance.
try { $initialProcess=ProcessEvidence }
catch {
    $available=@(Get-Process -Name MultiCharts,MultiCharts64 -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Id)
    throw ("Cannot verify requested MultiCharts PID "+$TrackerProcessId+". Available PID(s): "+($available -join ', ')+". Re-run with the correct isolated test PID; no automatic switch.")
}
if (!$OutputPath) {
    $folder=if (Test-Path -LiteralPath 'C:\MCExtras' -PathType Container) {'C:\MCExtras'} else {(Get-Location).Path}
    $OutputPath=Join-Path $folder ('MCST-Tracker-Accessibility-1.22.89-'+[DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss')+'.json')
}
$OutputPath=[IO.Path]::GetFullPath($OutputPath)
if (Test-Path -LiteralPath $OutputPath) { throw 'Output already exists; choose a fresh path.' }
$keyBytes=New-Object byte[] 32
$rng=[Security.Cryptography.RandomNumberGenerator]::Create()
try{$rng.GetBytes($keyBytes)}finally{$rng.Dispose()}
$SessionKey=[Convert]::ToBase64String($keyBytes)
$collected=[ordered]@{schema='MCST_TRACKER_ACCESSIBILITY_V1';version='1.22.89 / V210';pid=$TrackerProcessId;
    started_utc=(UtcNow);initial_process=$initialProcess;production_authorized=$false;confirmed_actual_rows='UNKNOWN';captures=@()}
function SaveReport {
    $collected.updated_utc=UtcNow
    $pending=$OutputPath+'.partial'
    $collected | ConvertTo-Json -Depth 16 | Set-Content -LiteralPath $pending -Encoding UTF8
    Move-Item -LiteralPath $pending -Destination $OutputPath -Force
}
function RunStage([string]$name) {
    Write-Host "Select $name in the specified MC Tracker, then return to this console."
    [void](Read-Host 'Press Enter to capture')
    $temp=Join-Path ([IO.Path]::GetTempPath()) ('MCST-UIA-'+[Guid]::NewGuid().ToString('N')+'.json')
    $p=$null
    try {
        $arg=@('-NoProfile','-NonInteractive','-STA','-File',('"' + $PSCommandPath + '"'),'-TrackerProcessId',"$TrackerProcessId",
            '-Worker','-Stage',('"' + $name + '"'),'-SessionKey',$SessionKey,'-WorkerOutput',('"' + $temp + '"'))
        $p=Start-Process -FilePath (Join-Path $PSHOME 'powershell.exe') -ArgumentList $arg -PassThru -WindowStyle Hidden
        if (!$p.WaitForExit($TimeoutSeconds*1000)) {
            try { $p.Kill(); [void]$p.WaitForExit(3000) } catch {}
            $capture=[ordered]@{stage=$name;status='UNKNOWN';error='worker_timeout';actual_rows='UNKNOWN';finished_utc=(UtcNow)}
            if (Test-Path -LiteralPath $temp) {
                try { $capture.partial_evidence=Get-Content -LiteralPath $temp -Raw | ConvertFrom-Json } catch {}
            }
        } elseif ($p.ExitCode -ne 0 -or !(Test-Path -LiteralPath $temp)) {
            $capture=[ordered]@{stage=$name;status='UNKNOWN';error='worker_failed';actual_rows='UNKNOWN';finished_utc=(UtcNow)}
        } else { $capture=Get-Content -LiteralPath $temp -Raw | ConvertFrom-Json }
    } catch {
        $capture=[ordered]@{stage=$name;status='UNKNOWN';error='worker_start_or_output_failed';actual_rows='UNKNOWN';finished_utc=(UtcNow)}
    } finally {
        if ($null -ne $p) { $p.Dispose() }
        Remove-Item -LiteralPath $temp,($temp+'.partial') -ErrorAction SilentlyContinue
    }
    Write-Host ('Result: '+$capture.status)
    $shownSamples=0
    foreach ($g in $capture.grids) {
        Write-Host ('Grid: '+$g.provider_rows+' x '+$g.provider_columns+'; '+$g.state+'; headers: '+($g.headers -join ' | '))
        foreach ($sample in @($g.samples | Where-Object { !$_.offscreen -and $null -ne $_.paper_numeric } | Select-Object -First 4)) {
            Write-Host ('  row '+($sample.row+1)+', column '+($sample.column+1)+': '+$sample.paper_numeric);$shownSamples++
        }
    }
    $manualSampleMatch='UNKNOWN'
    if ($shownSamples -gt 0) {
        $ans=Read-Host 'Do displayed headers and these visible numeric samples agree with MC? Y/N/?'
        if ($ans -in @('Y','N')) { $manualSampleMatch=$ans.ToUpperInvariant() }
    }
    $observed=Read-Host 'Actual non-empty row count shown in MC (number or ?; do NOT estimate)'
    if ($observed -notmatch '^\d{1,6}$') { $observed='UNKNOWN' }
    $collected.captures+=@([ordered]@{stage=$name;manual_observed_rows=$observed;manual_header_and_sample_match=$manualSampleMatch;capture=$capture})
    SaveReport
    Write-Host "Saved: $OutputPath"
}
SaveReport
foreach ($page in $script:pages) { RunStage $page }
Write-Host 'Optional: compare one nonempty page before and after manual scrolling/filtering.'
if ((Read-Host 'Capture extra samples? Y/N') -eq 'Y') {
    RunStage 'Same page before scroll'
    RunStage 'Same page after scroll'
    RunStage 'Same page after filter change'
}
Write-Host "Done. Send $OutputPath. No compatibility profile was authorized."
