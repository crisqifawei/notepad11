; Notepad11 (Win32 native) Windows installer script
; Prerequisites: full native runtime built in Bin\Release_x64_v143 (see Readme.md)
; Compile with Inno Setup 6: ISCC.exe Build\scripts\Notepad11-native-setup.iss

#define MyAppName "Notepad11"
#define MyAppVersion "7.26.1223.1"
#define MyAppExeName "Notepad11.exe"
#define SourceDir "..\..\Bin\Release_x64_v143"

[Setup]
; Keep AppId and UsePreviousAppDir stable so Inno Setup upgrades the previous
; installation in place instead of installing a second copy beside it.
AppId=Notepad11
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
UsePreviousAppDir=yes
DisableDirPage=auto
CloseApplications=force
RestartApplications=no
ChangesAssociations=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
SetupIconFile=..\..\res\Notepad11.ico
UninstallDisplayIcon={app}\{#MyAppExeName}
OutputDir=..\..\releases
OutputBaseFilename=Notepad11-windows-x64-setup-{#MyAppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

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

  { Older native installs used a different AppId, so Inno Setup cannot upgrade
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

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: "contextmenu"; Description: "Add Notepad11 to the Windows file context menu"

[InstallDelete]
; Remove Qt-edition runtime files left by an earlier installation in the same directory.
Type: files; Name: "{app}\Qt6*.dll"
Type: filesandordirs; Name: "{app}\platforms"
Type: filesandordirs; Name: "{app}\imageformats"
Type: filesandordirs; Name: "{app}\iconengines"
Type: filesandordirs; Name: "{app}\styles"
Type: filesandordirs; Name: "{app}\tls"
Type: filesandordirs; Name: "{app}\networkinformation"
Type: filesandordirs; Name: "{app}\generic"

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs; Excludes: "*.pdb,*.exp,*.lib,obj\*"

[Registry]
Root: HKCR; Subkey: "*\shell\Notepad11"; ValueType: string; ValueName: ""; ValueData: "Edit with Notepad11"; Tasks: contextmenu; Flags: uninsdeletekey
Root: HKCR; Subkey: "*\shell\Notepad11"; ValueType: string; ValueName: "Icon"; ValueData: "{app}\{#MyAppExeName},0"; Tasks: contextmenu
Root: HKCR; Subkey: "*\shell\Notepad11\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Tasks: contextmenu

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#StringChange(MyAppName, '&', '&&')}}"; Flags: nowait postinstall skipifsilent
