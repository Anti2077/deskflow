; SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
; SPDX-License-Identifier: MIT
#ifndef Version
  #error Version is required
#endif
#ifndef SourceRoot
  #error SourceRoot is required
#endif
[Setup]
; Preserve the December input-test installation identity and its settings.
AppId=DeskflowInputSensitivityTest
AppName=Deskflow Anti2077 Preview
AppVersion={#Version}
DefaultDirName={localappdata}\Programs\Deskflow-InputTest
DefaultGroupName=Deskflow Anti2077
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\..\dist
OutputBaseFilename=Deskflow-Anti2077-{#Version}-windows-x64-setup
Compression=lzma2
SolidCompression=yes
CloseApplications=yes
CloseApplicationsFilter=deskflow.exe,deskflow-core.exe
RestartApplications=no
UninstallDisplayIcon={app}\deskflow.exe
[Files]
Source: "{#SourceRoot}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs; Excludes: "settings\*"
Source: "{#SourceRoot}\settings\Deskflow.conf"; DestDir: "{app}\settings"; Flags: onlyifdoesntexist uninsneveruninstall
[Icons]
Name: "{group}\Deskflow Anti2077"; Filename: "{app}\deskflow.exe"
[Run]
Filename: "{app}\deskflow.exe"; Description: "Start Deskflow"; Flags: nowait runasoriginaluser
