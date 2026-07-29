#define AppName "ComAssistant"
#define AppVersion "0.6.0"
#define SourceDir "..\dist\ComAssistant"

[Setup]
AppId={{A6E8FD32-B7E8-42C8-8D19-C9CFB9C9D0E3}
AppName={#AppName}
AppVersion={#AppVersion}
DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
OutputDir=..\dist
OutputBaseFilename=ComAssistantSetup
Compression=lzma
SolidCompression=yes
ArchitecturesAllowed=x64
ArchitecturesInstallIn64BitMode=x64

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\ComAssistant.exe"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\ComAssistant.exe"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional icons:"

[Run]
Filename: "{app}\ComAssistant.exe"; Description: "Launch {#AppName}"; Flags: nowait postinstall skipifsilent

