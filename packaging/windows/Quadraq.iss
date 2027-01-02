#ifndef MyAppVersion
  #define MyAppVersion "1.0.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\..\dist-win"
#endif
#ifndef OutputName
  #define OutputName "Quadraq-Setup"
#endif

[Setup]
AppId={{8D6B4F2C-4F57-4F81-9E2E-7C5A8E9410B4}
AppName=Quadraq
AppVersion={#MyAppVersion}
AppPublisher=Fanfare (OpenRig)
AppPublisherURL=https://github.com/openrig-host/Quadraq
DefaultDirName={autopf64}\Fanfare\Quadraq
DefaultGroupName=Quadraq
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
Compression=lzma2/normal
SolidCompression=yes
WizardStyle=modern
OutputDir=.
OutputBaseFilename={#OutputName}
UninstallDisplayName=Quadraq {#MyAppVersion}

[Types]
Name: "full"; Description: "Full installation (VST3, CLAP & Standalone)"
Name: "custom"; Description: "Custom installation"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 Plugin (C:\Program Files\Common Files\VST3)"; Types: full custom
Name: "clap"; Description: "CLAP Plugin (C:\Program Files\Common Files\CLAP)"; Types: full custom
Name: "standalone"; Description: "Standalone Application (with ASIO/WASAPI)"; Types: full custom

[Files]
Source: "{#SourceDir}\Quadraq.vst3\*"; DestDir: "{commoncf64}\VST3\Quadraq.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#SourceDir}\Quadraq.clap"; DestDir: "{commoncf64}\CLAP"; Components: clap; Flags: ignoreversion
Source: "{#SourceDir}\Quadraq.exe"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion

[Icons]
Name: "{group}\Quadraq"; Filename: "{app}\Quadraq.exe"; Components: standalone
Name: "{group}\Uninstall Quadraq"; Filename: "{uninstallexe}"
