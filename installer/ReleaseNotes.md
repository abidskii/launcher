> [!WARNING]
> **Experimental beta. Use at your own risk.** Launcher is an unfinished personal project for testing. It is not a complete, production-ready product. Much of the code was generated with AI. Testing has been limited, and there has been no independent security audit.
>
> Bugs may cause crashes, open the wrong application, or interrupt your work. Save your work, check the selected result, and avoid using this beta for critical tasks. The installer and app are unsigned. Do not disable Windows security protections to run them.

## What you can try

Search Start menu shortcuts and registered Windows apps, including Paint and Calculator. Use **Ctrl+Space** to toggle Launcher, **Up/Down** to select a result, **Enter** to open it, and **Esc** to hide the window. Right-click the tray icon to quit.

## Before you install

Read the [experimental notice](https://github.com/abidskii/launcher/blob/v1.0.0-beta.1/installer/Experimental.txt) and [privacy notice](https://github.com/abidskii/launcher/blob/v1.0.0-beta.1/installer/Privacy.txt). Both sign-in startup and local usage history are optional and off by default in setup. Enabling history saves app identifiers, counts and timestamps in a local plain-text file. Uninstalling preserves that file.

1. Quit any running copy from the tray. Download `Launcher-1.0.0-beta.1-windows-x64-setup.exe` and `SHA256SUMS.txt`.
2. In PowerShell, run `Get-FileHash .\Launcher-1.0.0-beta.1-windows-x64-setup.exe -Algorithm SHA256` in the download folder. Compare the result with the installer entry in the checksum file. A match confirms file consistency only. If it differs, stop.
3. If you accept the risks, run setup and open **Launcher (abidskii)** from Start.

If **Ctrl+Space** conflicts with another app, click the tray icon. If a newly installed Store app is missing, quit and reopen Launcher.
