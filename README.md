# Launcher · Experimental beta

> [!WARNING]
> **Use Launcher at your own risk.** This is an unfinished personal project for testing. It is not a complete, production-ready product. Much of the code was generated with AI. Testing has been limited, and there has been no independent security audit. Bugs could cause crashes or open the wrong app. Save your work and avoid relying on Launcher for critical tasks.
>
> The installer and app are **unsigned**. Keep Windows security protections enabled. Read the [experimental software notice](installer/Experimental.txt) and [privacy notice](installer/Privacy.txt) before installing.

Launcher is a keyboard-first app launcher for Windows x64, built with C++20 and raylib. Press **Ctrl+Space**, type part of an app's name, and press **Enter** to open it.

![Launcher showing a search for Paint](docs/paint.png)

## Install and run

Get the [v1.0.0-beta.1 prerelease and checksums](https://github.com/abidskii/launcher/releases/tag/v1.0.0-beta.1). Quit any running copy of Launcher from its tray menu first.

1. Run `Launcher-1.0.0-beta.1-windows-x64-setup.exe` and review the warning and privacy notice.
2. Choose whether to start Launcher at sign-in and remember app launches locally. Both options are off by default.
3. Open **Launcher (abidskii)** from the Windows Start menu.

Setup installs for your Windows account under `%LOCALAPPDATA%\Programs\abidskii\Launcher` by default. If you have the source code instead, [build it locally](#build-from-source).

## Controls

| Action | Control |
| --- | --- |
| Show or hide Launcher | **Ctrl+Space** |
| Select a result | **Up** or **Down**, or click a row |
| Scroll through results | Mouse wheel |
| Open the selected app | **Enter** |
| Hide and clear the search | **Esc** or click outside the window |
| Change sign-in startup or quit | Right-click the tray icon |

Launcher stays in the tray after opening an app. If another program already uses **Ctrl+Space**, click the tray icon to reopen Launcher. Starting a second copy brings the existing window forward.

## Finding apps

Launcher indexes Start menu shortcuts for your account and all users, plus packaged apps registered with Windows, such as Paint and Calculator. It merges equivalent shortcuts and keeps entries with different launch arguments separate.

Try `vsc` for Visual Studio Code, `gchr` for Google Chrome, or `cmd` for Command Prompt. Fuzzy search matches letters in order, so you can skip letters. Search relevance takes priority over launch history.

![Launcher matching Calculator with a partial search](docs/calculator.png)

If an app is missing, check whether it appears in Start. Launcher watches the Start menu folders for shortcut changes. If a newly installed Store app doesn't appear, quit and reopen Launcher to refresh the index. For a portable app, add a shortcut to your Start menu Programs folder.

## Privacy and removal

Launcher keeps search text in memory and does not save queries or send analytics. It uses Windows Shell to load icons and open selected apps. Shortcuts and the programs they open can access network resources. Open only entries you trust.

With local ranking enabled, Launcher saves shortcut paths or app IDs, launch counts, and last launch times in plain text at `%LOCALAPPDATA%\Launcher\usage.tsv`. Frequently used apps appear first when the search is empty. For equally relevant matches, launch count and then recency break ties.

To change local ranking, rerun setup. To uninstall, quit Launcher from the tray and remove it through **Windows Settings > Apps > Installed apps**. Uninstalling preserves history. To erase it, quit Launcher and delete `usage.tsv`. See the [privacy notice](installer/Privacy.txt) for details.

## Build from source

Use Windows x64 with Git, CMake 3.24 or newer, and Visual Studio Build Tools with the C++ desktop workload and a Windows SDK. The first configuration fetches a pinned raylib 5.5 revision from GitHub.

Run these commands in PowerShell from the repository root.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\launcher.exe
```

**Local development builds enable history by default**, including Release builds made with the commands above. The [installer build](installer/README.md) uses `LAUNCHER_PACKAGE=ON` to make history opt-in.

For a console build, use Debug. These commands let you inspect the index and test a query without opening the launcher window.

```powershell
cmake --build build --config Debug
.\build\Debug\launcher.exe --list-apps
.\build\Debug\launcher.exe --list-apps paint
```

Use `--background` to start in the tray. The [benchmark guide](benchmarks/README.md) covers search speed, memory use, scrolling, and idle CPU and GPU measurements.
