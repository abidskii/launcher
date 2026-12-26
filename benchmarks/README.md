# Launcher benchmarks

Run these commands from the project root in PowerShell with the Windows CMake build configured.

## Stress test

```powershell
cmake --build build --config Release --target launcher_bench
.\build\Release\launcher_bench.exe | Tee-Object -FilePath build\bench.csv
```

The separate benchmark process reads the local shortcut index and opens an off-screen Raylib window. It never starts an indexed application or registers a hotkey. It checks 10,000 searches across ten queries, loads the icons, renders 1,000 wheel steps using the launcher's row renderer, and checks 1,000 native show/hide pairs without activating the window.

The CSV reports cumulative milliseconds from program entry through the first frame, then elapsed time within each workload. The closed row reports total elapsed time. Compare private memory and process handle counts at successive 100-step checkpoints after warm-up. Sustained growth warrants investigation. A plateau in a short test cannot rule out leaks.

The benchmark loads icons synchronously and uses a separate graphics context. Its memory measurements show which stages allocate memory within that process. Use the idle test for the actual launcher's footprint. The native window test excludes the tray, focus changes, and keyboard handling.

## Release idle test

Quit the running launcher from its tray menu first. Leave the desktop idle and the launcher focused during the visible sample.

```powershell
cmake --build build --config Release
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File .\benchmarks\idle.ps1 -Seconds 10 -LeaveRunning
```

The script uses English Windows performance counter names. It measures the computer with the launcher closed, then starts the Release executable, samples it while visible, and posts its hotkey message to hide it. Omit `-LeaveRunning` to close the test instance at the end. The startup time printed in the console measures the first visible window, including process creation and polling overhead. It does not measure a cold boot or completion of icon loading.

The script replaces `build/idle-summary.csv` and the three per-state CSV files on each run. Save copies before comparing revisions. CPU is measured across all logical processors. GPU is the mean of the busiest launcher engine at each sample. Blank GPU values indicate missing counters. Summary memory values are final samples in MiB. For comparisons, repeat on the same machine with similar background activity.
