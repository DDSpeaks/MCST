[CmdletBinding()]
param(
    [int]$TrackerProcessId = 0,
    [string]$OutputDirectory = '',
    [switch]$Worker
)
# Research only: selects Tracker pages, reads exposed fields, restores selected page.
# Never invokes buttons, changes column visibility, edits values or submits orders.
$ErrorActionPreference = 'Stop'
if (-not $OutputDirectory) {
    $OutputDirectory = Join-Path $env:TEMP ('MCST_Instrument_Research_' + (Get-Date -Format 'yyyyMMdd_HHmmss_fff'))
}
[void](New-Item -ItemType Directory -Path $OutputDirectory -Force)
$encoding = New-Object System.Text.UTF8Encoding($false)
function Save-Json($Name, $Data) {
    [IO.File]::WriteAllText((Join-Path $OutputDirectory $Name), (ConvertTo-Json -InputObject $Data -Depth 30), $encoding)
}
if (-not $Worker) {
    # Isolate all provider calls: a blocked accessibility provider cannot block Watchdog.
    $scriptLiteral = $PSCommandPath.Replace("'", "''")
    $directoryLiteral = $OutputDirectory.Replace("'", "''")
    $command = "& '$scriptLiteral' -Worker -TrackerProcessId $TrackerProcessId -OutputDirectory '$directoryLiteral'"
    $encoded = [Convert]::ToBase64String([Text.Encoding]::Unicode.GetBytes($command))
    $start = New-Object Diagnostics.ProcessStartInfo
    $start.FileName = Join-Path $PSHOME 'powershell.exe'
    $start.Arguments = '-NoProfile -STA -EncodedCommand ' + $encoded
    $start.UseShellExecute = $false
    $process = [Diagnostics.Process]::Start($start)
    if (-not $process.WaitForExit(90000)) {
        $process.Kill()
        Save-Json 'timeout.json' @{Status='Timed out';Detail='Provider exceeded 90 seconds. Partial files retained. Original tab restoration could not be guaranteed.'}
        Write-Warning 'Provider timed out. Check the original Tracker page; partial results were retained.'
    }
    Write-Host ('Research files: ' + $OutputDirectory)
    Write-Host 'Coverage: exposed UI fields only. Hidden columns and private instrument properties are not assumed.'
    Invoke-Item -LiteralPath $OutputDirectory
    return
}
Add-Type -AssemblyName UIAutomationClient,UIAutomationTypes
$ae = [System.Windows.Automation.AutomationElement]
$scope = [System.Windows.Automation.TreeScope]
$allCondition = [System.Windows.Automation.Condition]::TrueCondition
$report = [ordered]@{
    Version='1.22.49'; StartedUtc=[DateTime]::UtcNow.ToString('o'); ProcessId=$TrackerProcessId
    Coverage='Exposed Tracker UI fields; current filters apply; hidden columns/private data not enumerated'
    Limits=@{NodesPerPage=5000;RowsPerGrid=2000;ColumnsPerGrid=128;CellCharacters=4096;WorkerSeconds=90}
    Windows=@(); Errors=@(); Status='Partial'
}
function Read-Node($Element) {
    $current = $Element.Current
    $value = $null
    $valueStatus = 'No value pattern'
    if ($current.IsPassword) { $valueStatus = 'Password omitted' }
    else {
        $pattern = $null
        if ($Element.TryGetCurrentPattern([System.Windows.Automation.ValuePattern]::Pattern, [ref]$pattern)) {
            if ($current.ControlType -ne [System.Windows.Automation.ControlType]::Edit -or $pattern.Current.IsReadOnly) {
                $value = $pattern.Current.Value
                $valueStatus = 'Read'
            } else { $valueStatus='Editable field value omitted' }
        }
    }
    if ($value -and $value.Length -gt 4096) { $value=$value.Substring(0,4096); $valueStatus='Truncated' }
    [ordered]@{Name=$current.Name;Type=$current.ControlType.ProgrammaticName;AutomationId=$current.AutomationId;Offscreen=$current.IsOffscreen;Value=$value;ValueStatus=$valueStatus}
}
function Read-Grid($Element) {
    $pattern = $null
    if (-not $Element.TryGetCurrentPattern([System.Windows.Automation.GridPattern]::Pattern,[ref]$pattern)) { return $null }
    $rows = $pattern.Current.RowCount
    $columns = $pattern.Current.ColumnCount
    $result = [ordered]@{Name=$Element.Current.Name;Rows=$rows;Columns=$columns;Headers=@();Cells=(New-Object 'System.Collections.Generic.List[object]');Errors=@();Status='Partial'}
    $table = $null
    if ($Element.TryGetCurrentPattern([System.Windows.Automation.TablePattern]::Pattern,[ref]$table)) {
        try {
            foreach ($header in $table.Current.GetColumnHeaders()) { $result.Headers += $header.Current.Name }
        } catch { $result.Errors += ('Column headers unavailable: ' + $_.Exception.Message) }
    }
    if ($rows -lt 0 -or $columns -lt 0 -or $rows -gt 2000 -or $columns -gt 128) {
        $result.Errors += 'Grid exceeds capture limits; headers retained'
        return $result
    }
    for ($r=0; $r -lt $rows; $r++) {
        for ($c=0; $c -lt $columns; $c++) {
            try {
                $cell = $pattern.GetItem($r,$c)
                $record = Read-Node $cell
                $record['Row']=$r; $record['Column']=$c
                $result.Cells.Add($record)
            } catch { $result.Errors += "Cell [$r,$c]: $($_.Exception.Message)" }
        }
    }
    if ($pattern.Current.RowCount -ne $rows -or $pattern.Current.ColumnCount -ne $columns) {
        $result.Errors += 'Grid dimensions changed during capture'
    }
    if ($result.Errors.Count -eq 0) { $result.Status='Captured; values may change during live capture' }
    return $result
}
function Read-Page($Window, $Name) {
    $page = [ordered]@{Page=$Name;CapturedUtc=[DateTime]::UtcNow.ToString('o');Nodes=(New-Object 'System.Collections.Generic.List[object]');Grids=@();Errors=@()}
    $walker = [System.Windows.Automation.TreeWalker]::ControlViewWalker
    $queue = New-Object 'System.Collections.Generic.Queue[System.Windows.Automation.AutomationElement]'
    $queue.Enqueue($Window)
    $visited=0
    while ($queue.Count -gt 0 -and $visited -lt 5000) {
        $element = $queue.Dequeue(); $visited++
        try {
            $node=Read-Node $element
            # Only inspect descendants of the selected Tracker window.
            if ($node.Type -ne 'ControlType.Edit' -and -not $element.Current.IsPassword) { $page.Nodes.Add($node) }
            $grid=Read-Grid $element
            if ($null -ne $grid) { $page.Grids += $grid }
            $child=$walker.GetFirstChild($element)
            while ($null -ne $child -and $queue.Count -lt 5000) {
                $queue.Enqueue($child)
                $child=$walker.GetNextSibling($child)
            }
            if ($null -ne $child) { $page.Errors += 'Child enumeration limit reached' }
        } catch { $page.Errors += $_.Exception.Message }
    }
    if ($queue.Count -gt 0) { $page.Errors += 'Node limit reached' }
    return $page
}
try {
    $roots=$ae::RootElement.FindAll($scope::Children,$allCondition)
    $matches=@()
    $nameCondition=New-Object System.Windows.Automation.PropertyCondition($ae::NameProperty,'Order and Position Tracker')
    foreach ($candidate in $roots) {
        $current=$candidate.Current
        if ($current.Name -match '(?i)^Order and Position Tracker' -and
            ($TrackerProcessId -eq 0 -or $current.ProcessId -eq $TrackerProcessId)) { $matches += $candidate; continue }
        if ($TrackerProcessId -gt 0 -and $current.ProcessId -eq $TrackerProcessId) {
            $nested=$candidate.FindAll($scope::Descendants,$nameCondition)
            foreach ($item in $nested) {
                $probe=$item
                for ($depth=0; $depth -lt 6 -and $null -ne $probe; $depth++) {
                    $tabType=New-Object System.Windows.Automation.PropertyCondition($ae::ControlTypeProperty,[System.Windows.Automation.ControlType]::TabItem)
                    $items=$probe.FindAll($scope::Descendants,$tabType)
                    $names=@($items | ForEach-Object { $_.Current.Name })
                    if ($names -contains 'Orders' -and $names -contains 'Accounts') { $matches += $probe; break }
                    $probe=[System.Windows.Automation.TreeWalker]::ControlViewWalker.GetParent($probe)
                }
            }
        }
    }
    if ($matches.Count -eq 0) { throw 'No exposed Order and Position Tracker window found. Open it in MultiCharts and retry.' }
    $windowNumber=0
    foreach ($window in $matches) {
        $windowNumber++
        $entry=[ordered]@{Title=$window.Current.Name;ProcessId=$window.Current.ProcessId;Pages=@();Errors=@();Restored=$false}
        $tabCondition=New-Object System.Windows.Automation.PropertyCondition([System.Windows.Automation.AutomationElement]::ControlTypeProperty,[System.Windows.Automation.ControlType]::TabItem)
        $tabs=$window.FindAll($scope::Descendants,$tabCondition)
        $original=@()
        try {
            foreach ($tab in $tabs) {
                $selection=$null
                if ($tab.TryGetCurrentPattern([System.Windows.Automation.SelectionItemPattern]::Pattern,[ref]$selection) -and $selection.Current.IsSelected) { $original += $selection }
            }
            if ($tabs.Count -eq 0 -or $original.Count -eq 0) {
                $entry.Errors += 'No selectable TabItem controls exposed; current page only'
                $entry.Pages += Read-Page $window 'Current page (tab identity unavailable)'
                $tabs=@()
            }
            $tabNumber=0
            foreach ($tab in $tabs) {
                $tabNumber++
                $name=$tab.Current.Name
                if ($name -notmatch '^(Accounts|Orders|Open Positions|Strategy Positions|Positions History|Position History|Logs|Alerts)$') {
                    $entry.Errors += ('Unrecognized tab omitted: ' + $name); continue
                }
                $selection=$null
                if (-not $tab.TryGetCurrentPattern([System.Windows.Automation.SelectionItemPattern]::Pattern,[ref]$selection)) {
                    $entry.Errors += ('Tab selection unavailable: ' + $name); continue
                }
                $selection.Select()
                Start-Sleep -Milliseconds 350
                if (-not $selection.Current.IsSelected) { $entry.Errors += ('Selection not confirmed: ' + $name); continue }
                $page=Read-Page $window $name
                $entry.Pages += $page
                Save-Json ("window_{0}_page_{1}.json" -f $windowNumber,$tabNumber) $page
            }
        } finally {
            try {
                foreach ($selection in $original) { $selection.Select() }
                $entry.Restored=($original.Count -gt 0)
            } catch { $entry.Errors += ('Could not restore original tab: ' + $_.Exception.Message) }
            $report.Windows += $entry
            Save-Json 'instrument-fields.json' $report
        }
    }
    $report.Status='Finished; inspect per-page errors and coverage limits'
} catch { $report.Errors += $_.Exception.Message }
finally {
    $report.CompletedUtc=[DateTime]::UtcNow.ToString('o')
    Save-Json 'instrument-fields.json' $report
    $lines=New-Object 'System.Collections.Generic.List[string]'
    $lines.Add('MCST Tracker instrument field research 1.22.49')
    $lines.Add($report.Coverage)
    foreach ($window in $report.Windows) {
        $lines.Add(('Window: {0}; PID: {1}; restored: {2}' -f $window.Title,$window.ProcessId,$window.Restored))
        foreach ($page in $window.Pages) {
            $lines.Add(('Page: {0}; grids: {1}; nodes: {2}' -f $page.Page,$page.Grids.Count,$page.Nodes.Count))
            foreach ($node in $page.Nodes) {
                if ($node.Name -match '(?i)currency|instrument|symbol|exchange|point.?value|tick|multiplier|category|security.?type|asset.?type') {
                    $lines.Add(('  FIELD CANDIDATE (meaning unverified): {0} | {1}' -f $node.Name,$node.Value))
                }
            }
            foreach ($grid in $page.Grids) { $lines.Add(('  Grid: {0}; rows: {1}; columns: {2}; headers: {3}' -f $grid.Name,$grid.Rows,$grid.Columns,($grid.Headers -join ' | '))) }
            foreach ($errorText in $page.Errors) { $lines.Add('  ERROR: ' + $errorText) }
            foreach ($grid in $page.Grids) { foreach ($errorText in $grid.Errors) { $lines.Add('  GRID ERROR: ' + $errorText) } }
        }
        foreach ($errorText in $window.Errors) { $lines.Add('ERROR: ' + $errorText) }
    }
    foreach ($errorText in $report.Errors) { $lines.Add('ERROR: ' + $errorText) }
    [IO.File]::WriteAllLines((Join-Path $OutputDirectory 'SUMMARY.txt'),$lines,$encoding)
}
