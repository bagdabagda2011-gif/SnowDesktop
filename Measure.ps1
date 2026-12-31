$p=Start-Process .\build\SnowDesktop.exe --profile-full -PassThru
$timer=[Diagnostics.Stopwatch]::StartNew()
$last=0;$cpu=0;$gpu=0;$gt=0
while(!$p.HasExited){Start-Sleep -Seconds 2;$p.Refresh();if($p.HasExited){break};$t=$timer.Elapsed.TotalSeconds;$u=$p.TotalProcessorTime.TotalSeconds;$g=Get-CimInstance -Query "select RunningTime,Timestamp_Sys100NS from Win32_PerfRawData_GPUPerformanceCounters_GPUEngine where Name like 'pid_$($p.Id)_%3D'"|Select-Object -First 1
if($g -and $gt -gt 0 -and $g.Timestamp_Sys100NS -gt $gt){$util=100*($g.RunningTime-$gpu)/($g.Timestamp_Sys100NS-$gt)}else{$util=-1}
'{0:n1}s {1:n2}% {2:n1}MiB gpu {3:n2}%' -f $t,(100*($u-$cpu)/($t-$last)/[Environment]::ProcessorCount),($p.WorkingSet64/1MB),$util;$cpu=$u;$last=$t;$gpu=$g.RunningTime;$gt=$g.Timestamp_Sys100NS}
Start-Sleep -Milliseconds 500
Get-Content "$env:LOCALAPPDATA\SnowDesktop\events.log"

