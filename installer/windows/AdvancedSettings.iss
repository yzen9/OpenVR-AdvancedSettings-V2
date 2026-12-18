; Inno Setup script for the Windows x64 installer.
; Built in CI with: iscc /DAppVersion=<version> /DSourceDir=<package folder>
;                        /DOutputDir=<folder> AdvancedSettings.iss

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef SourceDir
  #error SourceDir must point to the packaged AdvancedSettings folder
#endif
#ifndef OutputDir
  #define OutputDir "."
#endif

[Setup]
AppId={{6D3A8E2C-4F1B-4C57-9B0E-2A7F5C1D8E43}
AppName=OpenVR Advanced Settings
AppVersion={#AppVersion}
AppVerName=OpenVR Advanced Settings {#AppVersion}
AppPublisher=Yzen
AppCopyright=Copyright (C) 2026 Yzen. Based on OpenVR Advanced Settings by its contributors. GPL-3.0.
VersionInfoCompany=Yzen
VersionInfoCopyright=Copyright (C) 2026 Yzen
VersionInfoVersion={#AppVersion}
AppPublisherURL=https://github.com/yzen9/OpenVR-AdvancedSettings-V2
DefaultDirName={autopf}\OpenVR-AdvancedSettings
DefaultGroupName=OpenVR Advanced Settings
DisableProgramGroupPage=yes
LicenseFile=..\..\LICENSE
OutputDir={#OutputDir}
OutputBaseFilename=AdvancedSettings-{#AppVersion}-windows-x64-setup
SetupIconFile=..\..\src\res\img\icons\advicon256px.ico
UninstallDisplayIcon={app}\AdvancedSettings.exe
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "french"; MessagesFile: "compiler:Languages\French.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\OpenVR Advanced Settings"; Filename: "{app}\AdvancedSettings.exe"
Name: "{group}\{cm:UninstallProgram,OpenVR Advanced Settings}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\OpenVR Advanced Settings"; Filename: "{app}\AdvancedSettings.exe"; Tasks: desktopicon

[Run]
; Registers the application with SteamVR so it starts with it.
Filename: "{app}\AdvancedSettings.exe"; Parameters: "--force-install-manifest"; Flags: runhidden waituntilterminated; StatusMsg: "Registering with SteamVR..."
Filename: "{app}\AdvancedSettings.exe"; Description: "{cm:LaunchProgram,OpenVR Advanced Settings}"; Flags: nowait postinstall skipifsilent unchecked

[UninstallRun]
Filename: "{app}\AdvancedSettings.exe"; Parameters: "--force-remove-manifest"; Flags: runhidden waituntilterminated; RunOnceId: "RemoveManifest"

[UninstallDelete]
Type: filesandordirs; Name: "{app}"
