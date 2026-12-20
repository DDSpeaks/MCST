#requires -Version 5.1
using namespace System.Windows.Automation
param([string]$Replay,[string]$Phase,[string]$Dir,[int]$OwnerId=0)
$ErrorActionPreference='Stop'
if($Phase -and $Phase -notin "List","Stocks","Settings"){throw "Invalid phase"}
function Save-QM($file,$obj){
    ConvertTo-Json -InputObject $obj -Depth 8 | Set-Content -LiteralPath (Join-Path $Dir $file) -Encoding UTF8
}
function Read-QM($file){
    Get-Content -LiteralPath (Join-Path $Dir $file) -Raw -Encoding UTF8 | ConvertFrom-Json
}
function Get-QMFields($step,$nodes){
    $out=[ordered]@{}
    $map=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'Fields.json') -Raw -Encoding UTF8 | ConvertFrom-Json
    foreach($spec in $map.$step){
        $key=$spec.Key
        $out[$key]=$null
        $hits=@($nodes | Where-Object {$_.Id -eq $spec.Id -and $_.Class -eq $spec.Class})
        if($hits.Count -ne 1){continue}
        $v=([string]$hits[0].Value).Trim()
        if(!$v){$v=([string]$hits[0].Name).Trim()}
        if($v){$out[$key]=$v}
    }
    if($step -eq 'Settings'){
        $out.Currency=$null
        if($out.CurrencyRaw -cmatch '^(?:Use Exchange Settings [(]([A-Z]{3})[)]|([A-Z]{3}))$'){
            $out.Currency=if($Matches[1]){$Matches[1]}else{$Matches[2]}
        }
    }else{
        $out.InstrumentType=$null
        if(@($nodes | Where-Object {$_.Class -eq '#32770' -and $_.Name -eq 'Stock'}).Count -eq 1){$out.InstrumentType='Stock'}
    }
    return $out
}
function Complete-QM($report,$stocks,$settings){
    $b=$report.Stocks
    $c=$report.Settings
    $report['Comparison']='INCOMPLETE'
    $report['ListVerified']=$false
    if(!$stocks.Handle -or !$stocks.Process -or $stocks.Handle -ne $settings.Handle -or
       $stocks.Process -ne $settings.Process -or $stocks.Title -ne 'IONQ:xnys - Edit Symbol' -or
       $settings.Title -ne $stocks.Title -or $b.Symbol -ne 'IONQ:xnys'){return}
    if(!$b.Source -or !$b.InstrumentType -or !$c.Currency -or !$c.Exchange -or !$c.PriceScale -or !$c.MinMovement -or !$c.BigPointValue){return}
    $report.Comparison='DIALOG_COMPLETE_LIST_UNVERIFIED'
    $row=$report.List
    if($row.RowCountFound -eq 1 -and $row.Symbol -eq $b.Symbol -and $row.Source -and $row.Exchange -and $row.Category){
        $report.Comparison='LIST_CONFLICT'
        if($row.Source -eq $b.Source -and $row.Exchange -eq $c.Exchange -and $row.Category -in 'Stock','Stocks'){
            $report.ListVerified=$true
            $report.Comparison='LIST_DIALOG_MATCH'
        }
    }
}
function Write-QMCache($report){
    if($report.Comparison -notin 'DIALOG_COMPLETE_LIST_UNVERIFIED','LIST_DIALOG_MATCH'){
        Write-Warning 'Cache unchanged. Check report and prior cache age.'
        return
    }
    $b=$report.Stocks
    $c=$report.Settings
    $values=@($report.Time,$b.Symbol,$b.Source,$b.InstrumentType,$c.Exchange,$c.Currency,$c.PriceScale,$c.MinMovement,$c.BigPointValue,$report.Comparison)
    foreach($v in $values){if($v -notmatch '^[ -~]{1,100}$'){throw 'Invalid cache field'}}
    $folder='C:\MCExtras\QMCache'
    [void][IO.Directory]::CreateDirectory($folder)
    $target=Join-Path $folder 'IONQ_xnys.tsv'
    $tmp=Join-Path $folder ([guid]::NewGuid().ToString())
    try{
        [IO.File]::WriteAllText($tmp,($values -join "`t"),[Text.Encoding]::ASCII)
        if([IO.File]::Exists($target)){[IO.File]::Replace($tmp,$target,($tmp+".bak")); [IO.File]::Delete($tmp+".bak")}
        else{[IO.File]::Move($tmp,$target)}
        Write-Host "Cache $target"
    }finally{if([IO.File]::Exists($tmp)){[IO.File]::Delete($tmp)}}
}
if($Replay){
    $Dir=$Replay
    $report=[ordered]@{Version='QM 1.2';Mode='Replay';BrokerMapping='UNVERIFIED'}
    foreach($step in 'List','Stocks','Settings'){
        $data=Read-QM "$step.json"
        if($data.Error){throw $data.Error}
        if($step -eq 'List'){$report[$step]=$data.Fields}
        else{$report[$step]=Get-QMFields $step $data.Raw}
    }
    Complete-QM $report (Read-QM 'Stocks.json') (Read-QM 'Settings.json')
    $report | ConvertTo-Json -Depth 8
    return
}
if(!$Phase){
    $Dir='C:\MCExtras\QM_IONQ_'+(Get-Date -Format yyyyMMdd_HHmmss_fff)
    New-Item -ItemType Directory -Path $Dir | Out-Null
    Write-Host "Tulokset $Dir"
    $report=[ordered]@{Version='QM 1.2';Time=(Get-Date).ToString('o');BrokerMapping='UNVERIFIED'}
    $captures=@{}
    foreach($step in 'List','Stocks','Settings'){
        $hint=switch($step){
            List {'Valitse QuoteManagerissa IONQ:xnys-rivi. Sulje Edit Symbol ensin.'}
            Stocks {'Avaa IONQ:xnys - Edit Symbol ja Stocks. Pida tiedot ennallaan.'}
            Settings {'Vaihda samassa ikkunassa Settings-valilehdelle.'}
        }
        [void](Read-Host "$hint Palaa PowerShelliin ja paina Enter")
        try{
            $argsText='-NoProfile -STA -File "'+$PSCommandPath+'" -Phase '+$step+' -Dir "'+$Dir+'" -OwnerId '+$OwnerId
            $child=Start-Process -FilePath "$PSHOME\powershell.exe" -ArgumentList $argsText -NoNewWindow -PassThru
            if(!$child.WaitForExit(45000)){
                if(!$child.HasExited){$child.Kill()}
                throw 'UIA timeout 45 s'
            }
            $data=Read-QM "$step.json"
            if($data.Error){throw $data.Error}
            $captures[$step]=$data
            $OwnerId=$data.Process
            $report[$step]=$data.Fields
            $data.Fields | Format-List | Out-Host
        }catch{
            $report[$step]=@{Error=$_.Exception.Message}
            Write-Warning $_.Exception.Message
        }
        Save-QM 'Report.json' $report
    }
    Complete-QM $report $captures.Stocks $captures.Settings
    Save-QM 'Report.json' $report
    Write-Host (Read-QM 'Report.json').Comparison
    try{Write-QMCache $report}catch{Write-Warning $_.Exception.Message}
    Compress-Archive -Path "$Dir\*.json" -DestinationPath "$Dir.zip"
    Write-Host "ZIP $Dir.zip"
    return
}
try{
    Add-Type -AssemblyName @('UIAutomationClient','UIAutomationTypes')
    $all=[Condition]::TrueCondition
    $desktop=[AutomationElement]::RootElement
    $main=@($desktop.FindAll([TreeScope]::Children,$all) | Where-Object {
        try{
            $w=$_.Current
            $proc=(Get-Process -Id $w.ProcessId).ProcessName
            ($proc -match '^(MC)?QuoteManager(64)?$' -or $w.Name -match '^(MultiCharts\s*[- ]\s*)?Quote\s*Manager\b') -and
            $w.Name -notmatch 'Edit Symbol' -and (!$OwnerId -or $OwnerId -eq $w.ProcessId)
        }catch{$false}
    })
    if($main.Count -ne 1){throw "QuoteManager main windows found $($main.Count). Expected one."}
    $root=$main[0]
    $OwnerId=$root.Current.ProcessId
    if($Phase -ne 'List'){
        $filter=[PropertyCondition]::new([AutomationElement]::NameProperty,'IONQ:xnys - Edit Symbol',[PropertyConditionFlags]::IgnoreCase)
        $dialogs=@($desktop.FindAll([TreeScope]::Children,$filter) | Where-Object {$_.Current.ProcessId -eq $OwnerId})
        if(!$dialogs.Count){$dialogs=@($root.FindAll([TreeScope]::Descendants,$filter) | Where-Object {$_.Current.ProcessId -eq $OwnerId})}
        if($dialogs.Count -ne 1){throw 'Open one IONQ:xnys - Edit Symbol dialog.'}
        $root=$dialogs[0]
        if($Phase -eq 'Settings' -and (Test-Path "$Dir\Stocks.json")){
            $old=Read-QM 'Stocks.json'
            if($old.Handle -and $old.Handle -ne $root.Current.NativeWindowHandle){throw 'Dialog changed'}
        }
    }
    function Get-QMNode($el){
        $n=$el.Current
        if($n.IsPassword -or $n.IsOffscreen -or $n.ProcessId -ne $OwnerId){return}
        $r=$n.BoundingRectangle
        if($r.IsEmpty){return}
        $v=''; $method=''; $p=$null; $label=''
        try{$label=([string]$n.LabeledBy.Current.Name).TrimEnd(':')}catch{}
        try{if($el.TryGetCurrentPattern([ValuePattern]::Pattern,[ref]$p)){
            $v=$p.Current.Value; $method='Value'
        }}catch{}
        if(!$v -and $n.ControlType -eq [ControlType]::ComboBox){
            try{if($el.TryGetCurrentPattern([SelectionPattern]::Pattern,[ref]$p)){
                $sel=$p.Current.GetSelection()
                if($sel.Length -eq 1){$v=$sel[0].Current.Name; $method='Selection'}
            }}catch{}
        }
        [pscustomobject]@{Name=[string]$n.Name;Label=$label;Value=$v;Via=$method;Id=$n.AutomationId
            Class=$n.ClassName;Type=$n.ControlType.ProgrammaticName.Split('.')[-1]
            X=$r.Left;Y=($r.Top+$r.Height/2);Height=$r.Height;Right=$r.Right}
    }
    $fields=[ordered]@{}
    if($Phase -eq 'List'){
        $headers=@($root.FindAll([TreeScope]::Descendants,[PropertyCondition]::new([AutomationElement]::ControlTypeProperty,[ControlType]::HeaderItem)) | ForEach-Object {Get-QMNode $_})
        $rows=@()
        foreach($type in [ControlType]::List,[ControlType]::DataGrid,[ControlType]::Table){
            $cond=[PropertyCondition]::new([AutomationElement]::ControlTypeProperty,$type)
            foreach($grid in $root.FindAll([TreeScope]::Descendants,$cond)){
                $pat=$null
                if(!$grid.TryGetCurrentPattern([SelectionPattern]::Pattern,[ref]$pat)){continue}
                foreach($item in $pat.Current.GetSelection()){
                    if($item.Current.Name -notmatch '^IONQ:xnys(\s|$)'){continue}
                    $rows+=@($item)
                }
            }
        }
        if(!$rows.Count){
            $exact=[PropertyCondition]::new([AutomationElement]::NameProperty,'IONQ:xnys')
            $rows=@($root.FindAll([TreeScope]::Descendants,$exact) | Where-Object {
                !$_.Current.IsOffscreen -and $_.Current.ControlType -in [ControlType]::ListItem,[ControlType]::DataItem
            })
        }
        $nodes=@($headers)
        if($rows.Count -eq 1){
            $fields.Symbol=$rows[0].Current.Name
            $cells=@($rows[0].FindAll([TreeScope]::Subtree,$all) | ForEach-Object {Get-QMNode $_})
            $nodes+=$cells
            foreach($key in 'Exchange','Category','Source'){
                $rx=@{Exchange='^Exchange';Category='^Category$';Source='^Data Source$'}[$key]
                $h=@($headers | Where-Object {$_.Name -match $rx})
                if($h.Count -ne 1){continue}
                $cell=@($cells | Where-Object {$_.X -ge ($h[0].X-2) -and $_.Right -le ($h[0].Right+2) -and ($_.Name -or $_.Value)})
                if($cell.Count -eq 1){
                    $fields[$key]=if($cell[0].Value){$cell[0].Value}else{$cell[0].Name}
                }
            }
        }
        $fields.RowCountFound=$rows.Count
        if(!$rows.Count){
            $nodes+=@($root.FindAll([TreeScope]::Descendants,$all) | ForEach-Object {Get-QMNode $_} |
                Where-Object {$_.Name -match '^IONQ:xnys(\s|$)' -or $_.Value -eq 'IONQ:xnys'} | Select-Object -First 12)
        }
    }else{
        $nodes=@($root.FindAll([TreeScope]::Descendants,$all) | ForEach-Object {Get-QMNode $_})
        $fields=Get-QMFields $Phase $nodes
    }
    Save-QM "$Phase.json" @{Process=$OwnerId;Handle=$root.Current.NativeWindowHandle;Title=$root.Current.Name;Fields=$fields;Raw=$nodes}
}catch{Save-QM "$Phase.json" @{Error=$_.Exception.Message;Line=$_.InvocationInfo.ScriptLineNumber}}
