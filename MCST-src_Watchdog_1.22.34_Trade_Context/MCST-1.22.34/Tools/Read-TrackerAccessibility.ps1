param([Parameter(Mandatory=$true)][int]$TrackerProcessId)
# Read-only accessibility probe. Does not select tabs, invoke controls or call private getters.
Add-Type -AssemblyName UIAutomationClient,UIAutomationTypes
$root=[System.Windows.Automation.AutomationElement]::RootElement
$condition=New-Object System.Windows.Automation.PropertyCondition([System.Windows.Automation.AutomationElement]::ProcessIdProperty,$TrackerProcessId)
$windows=$root.FindAll([System.Windows.Automation.TreeScope]::Children,$condition)
foreach($window in $windows){
  $all=$window.FindAll([System.Windows.Automation.TreeScope]::Descendants,[System.Windows.Automation.Condition]::TrueCondition)
  $count=0
  foreach($element in $all){
    if(++$count -gt 5000){break}
    try {
      $current=$element.Current
      $pattern=$null
      $value=''
      if($element.TryGetCurrentPattern([System.Windows.Automation.ValuePattern]::Pattern,[ref]$pattern)){$value=$pattern.Current.Value}
      if($current.Name -or $value){[pscustomobject]@{Name=$current.Name;Type=$current.ControlType.ProgrammaticName;Value=$value;AutomationId=$current.AutomationId}}
    } catch { Write-Verbose $_ }
  }
}
