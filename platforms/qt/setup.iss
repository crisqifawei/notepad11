; Notepad11 (Qt) Windows installer script
; Build prerequisites: compiled Qt build under platforms\qt\build (exe + DLLs + plugin dirs)

#define MyAppName "Notepad11"
#define MyAppVersion "7.26.16"
#define MyAppPublisher "Notepad11"
#define MyAppExeName "Notepad11.exe"

[Setup]
AppId=Notepad11
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
UsePreviousAppDir=yes
CloseApplications=force
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
DisableProgramGroupPage=yes
OutputDir=..\..\releases
OutputBaseFilename=Notepad11-windows-x64-setup-{#MyAppVersion}
SetupIconFile=assets\logo.ico
UninstallDisplayIcon={app}\{#MyAppExeName}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ChangesAssociations=yes

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Code]
function RemoveLegacyUninstaller(const FileName: String): Boolean;
var
  OldUninstaller: String;
  ResultCode: Integer;
begin
  OldUninstaller := AddBackslash(ExpandConstant('{userpf}\{#MyAppName}')) + FileName;
  Result := True;
  if FileExists(OldUninstaller) then
    Result := Exec(OldUninstaller, '/VERYSILENT /SUPPRESSMSGBOXES /NORESTART', '',
      SW_HIDE, ewWaitUntilTerminated, ResultCode);
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
var
  OldInstallDir: String;
begin
  Result := '';
  OldInstallDir := ExpandConstant('{userpf}\{#MyAppName}');

  { Remove legacy per-user installations before installing into Program Files.
    Their old AppId differs from this installer, so Inno Setup cannot upgrade
    them automatically. Run both possible legacy uninstallers because repeated
    old installs can leave unins000.exe and unins001.exe side by side. }
  if not RemoveLegacyUninstaller('unins001.exe') then
  begin
    Result := 'Could not remove the previous per-user installation.';
    Exit;
  end;
  if not RemoveLegacyUninstaller('unins000.exe') then
  begin
    Result := 'Could not remove the previous per-user installation.';
    Exit;
  end;

  if FileExists(AddBackslash(OldInstallDir) + '{#MyAppExeName}') then
    Result := 'The previous per-user installation is still present. Close Notepad11 and run the installer again.';
end;

[Files]
Source: "build\Notepad11.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "build\Notepad11.exe.manifest"; DestDir: "{app}"; Flags: ignoreversion
Source: "build\*.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "build\platforms\*"; DestDir: "{app}\platforms"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "build\imageformats\*"; DestDir: "{app}\imageformats"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "build\iconengines\*"; DestDir: "{app}\iconengines"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "build\styles\*"; DestDir: "{app}\styles"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "build\tls\*"; DestDir: "{app}\tls"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "build\networkinformation\*"; DestDir: "{app}\networkinformation"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "build\generic\*"; DestDir: "{app}\generic"; Flags: ignoreversion recursesubdirs createallsubdirs

[Registry]
; 所有文件的右键菜单 "Edit with Notepad11"（*\shell）；顶层键加 uninsdeletekey 以便卸载时删除整棵键树
Root: HKCR; Subkey: "*\shell\Notepad11"; ValueType: string; ValueName: ""; ValueData: "Edit with Notepad11"; Flags: uninsdeletekey
Root: HKCR; Subkey: "*\shell\Notepad11"; ValueType: string; ValueName: "Icon"; ValueData: "{app}\{#MyAppExeName},0"
Root: HKCR; Subkey: "*\shell\Notepad11\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent
