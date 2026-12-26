#define AppVersion "1.0.0-beta.1"
[Setup]
AppId=abidskii.Launcher
AppName=Launcher
AppVersion={#AppVersion}
VersionInfoVersion=1.0.0.1
AppVerName=Launcher {#AppVersion} (Experimental)
AppPublisher=abidskii
DefaultDirName={localappdata}\Programs\abidskii\Launcher
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\build\dist
OutputBaseFilename=Launcher-{#AppVersion}-windows-x64-setup
UninstallDisplayIcon={app}\launcher.exe
WizardStyle=modern
Compression=lzma2
SolidCompression=yes
LicenseFile=Experimental.txt
InfoBeforeFile=Privacy.txt
DisableProgramGroupPage=yes
UsePreviousTasks=no
RestartApplications=no
CloseApplications=no

[Messages]
WizardLicense=Experimental beta - use at your own risk
LicenseLabel=Launcher is an unfinished, AI-assisted personal project.
LicenseLabel3=Read this warning before deciding whether to install Launcher.
LicenseAccepted=I &understand the risks and choose to continue.
LicenseNotAccepted=I &do not want to continue.

[Tasks]
Name: "startup"; Description: "Start Launcher in the tray when I sign in"; Flags: unchecked
Name: "history"; Description: "Remember app launches locally to rank results"; Flags: unchecked

[Files]
Source: "..\build\package\Release\launcher.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "Privacy.txt"; DestDir: "{app}"
Source: "Experimental.txt"; DestDir: "{app}"
Source: "..\build\_deps\raylib-src\LICENSE"; DestDir: "{app}"; DestName: "raylib-LICENSE.txt"
Source: "..\build\_deps\raylib-src\src\external\glfw\LICENSE.md"; DestDir: "{app}"; DestName: "glfw-LICENSE.md"

[Icons]
Name: "{userprograms}\Launcher (abidskii)"; Filename: "{app}\launcher.exe"; WorkingDir: "{app}"

[Registry]
Root: HKCU; Subkey: "Software\abidskii\Launcher"; ValueType: dword; ValueName: "LocalHistory"; ValueData: "1"; Tasks: history; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\abidskii\Launcher"; ValueType: dword; ValueName: "LocalHistory"; ValueData: "0"; Tasks: not history; Flags: uninsdeletevalue uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: string; ValueName: "abidskii.Launcher"; ValueData: """{app}\launcher.exe"" --background"; Tasks: startup

[Code]
function InitializeSetup(): Boolean;
begin
  Result := not WizardSilent or (ExpandConstant('{param:AcceptExperimental|0}') = '1');
  if not Result then
    Log('Silent setup requires explicit acknowledgment of Experimental.txt.');
end;

procedure RemoveOwnedStartup;
var
  Command: String;
begin
  if RegQueryStringValue(HKCU, 'Software\Microsoft\Windows\CurrentVersion\Run',
     'abidskii.Launcher', Command) and
     (CompareText(Command, ExpandConstant('"{app}\launcher.exe" --background')) = 0) then
    RegDeleteValue(HKCU, 'Software\Microsoft\Windows\CurrentVersion\Run', 'abidskii.Launcher');
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if (CurStep = ssPostInstall) and not WizardIsTaskSelected('startup') then
    RemoveOwnedStartup;
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep = usUninstall then
    RemoveOwnedStartup;
end;
