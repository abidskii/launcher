param([ValidateRange(3,120)][int]$Seconds = 10, [switch]$LeaveRunning)
$ErrorActionPreference = 'Stop'
$build = (Resolve-Path "$PSScriptRoot\..\build").Path
$exe = (Resolve-Path "$build\Release\launcher.exe").Path
if (Get-Process launcher -ErrorAction SilentlyContinue) {
    throw "Quit the launcher before measuring a new instance."
}
Add-Type @"
using System;
using System.Runtime.InteropServices;
using System.Text;
public class LaunchProbe {
delegate bool Callback(IntPtr h,IntPtr p);
[DllImport("user32.dll")] static extern bool EnumWindows(Callback fn,IntPtr p);
[DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h,out uint id);
[DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowTextW(IntPtr h, StringBuilder title,int size);
[DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
[DllImport("user32.dll")] public static extern bool PostMessageW(IntPtr h,uint msg,int w,int l);
public static IntPtr Find(uint pid) {
 IntPtr win = IntPtr.Zero;
 EnumWindows((h,p)=>{uint id; GetWindowThreadProcessId(h,out id);
 if(id==pid) {var t=new StringBuilder(128); GetWindowTextW(h,t,128);if(t.ToString()=="Launcher") win=h;}
 return true;},IntPtr.Zero);
 return win;
}
}
"@

function Measure-Idle($app, $handle, $phase) {
    $paths = @('\Processor(_Total)\% Processor Time', '\Memory\Available MBytes')
    if ($app) {
        $paths += "\GPU Engine(pid_$($app.Id)_*)\Utilization Percentage"
        $app.Refresh()
        $start = $app.TotalProcessorTime.TotalMilliseconds
    }
    $clock = [Diagnostics.Stopwatch]::StartNew()
    $rows = @(Get-Counter $paths -MaxSamples $Seconds -SampleInterval 1 -ErrorAction SilentlyContinue |
        ForEach-Object {
            $samples = $_.CounterSamples | Where-Object Status -le 1
            $gpu = $samples | Where-Object InstanceName -like "pid_*" | Measure-Object CookedValue -Maximum
            if ($app) {
                $app.Refresh()
                if ($app.HasExited -or [LaunchProbe]::IsWindowVisible($handle) -ne ($phase -eq 'visible')) {
                    throw "Window changed during $phase measurement. Rerun without clicking elsewhere."
                }
                $work = $app.WorkingSet64 / 1MB
                $privateMiB = $app.PrivateMemorySize64 / 1MB
                $cpuMs = $app.TotalProcessorTime.TotalMilliseconds - $start
            }
            [pscustomobject]@{
                phase = $phase
                elapsed = $clock.Elapsed.TotalSeconds
                systemCPU = ($samples | Where-Object Path -like '*processor time').CookedValue
                availableMiB = ($samples | Where-Object Path -like '*available mbytes').CookedValue
                cpuMs = $cpuMs
                gpu = $gpu.Maximum
                residentMiB = $work
                privateMiB = $privateMiB
            }
        })
    if ($rows.Count -ne $Seconds) { throw "Missing samples for $phase" }
    $rows | Export-Csv "$build\idle-$phase.csv" -NoTypeInformation
    $last = $rows[-1]
    [pscustomobject]@{
        phase = $phase
        systemCPU = ($rows | Measure-Object systemCPU -Average).Average
        appCPU = $(if ($app) { $last.cpuMs / (10 * $last.elapsed * [Environment]::ProcessorCount) })
        appGPU = $(if ($app) { ($rows | Measure-Object gpu -Average).Average })
        residentMiB = $last.residentMiB
        privateMiB = $last.privateMiB
    }
}

$summary = @(Measure-Idle $null 0 'closed')
$clock = [Diagnostics.Stopwatch]::StartNew()
$app = Start-Process -FilePath $exe -PassThru
$handle = [IntPtr]::Zero
try {
    do {
        $handle = [LaunchProbe]::Find($app.Id)
        if ($handle -and [LaunchProbe]::IsWindowVisible($handle)) { break }
        if ($app.HasExited -or $clock.Elapsed.TotalSeconds -gt 10) { throw 'Launcher startup failed' }
        Start-Sleep -Milliseconds 5
    } while ($true)
    "Time to visible window (ms): $($clock.ElapsedMilliseconds)"
    Start-Sleep -Seconds 3
    $summary += Measure-Idle $app $handle 'visible'
    [void][LaunchProbe]::PostMessageW($handle, 786, 1, 0) # WM_HOTKEY
    Start-Sleep -Seconds 1
    $summary += Measure-Idle $app $handle 'hidden'
    $summary | Export-Csv "$build\idle-summary.csv" -NoTypeInformation
    $summary | Format-Table -AutoSize
} finally {
    if ($handle -and !$LeaveRunning) {
        [void][LaunchProbe]::PostMessageW($handle, 16, 0, 0) # WM_CLOSE
        if (!$app.WaitForExit(3000)) { Write-Warning "Quit Launcher from its tray menu." }
    }
}
