; Windows installer, for Inno Setup 6.7 or later. Built by .github/workflows/packages.yml:
;   ISCC /DVersion=1.0.0 /DSource=<folder with cronolata.exe and licencas> packaging\windows\cronolata.iss
#ifndef Version
  #error Version is missing: /DVersion=1.0.0
#endif
#ifndef Source
  #error Source is missing: /DSource=folder
#endif
#define Site "https://github.com/Josea4848/cronolata"

[Setup]
AppId={{7C1B3D52-4E0A-4C57-9A57-1977C2089224}
AppName=Cronolata
AppVersion={#Version}
AppVerName=Cronolata {#Version}
AppPublisher=Josea4848
AppPublisherURL={#Site}
AppSupportURL={#Site}/issues
AppUpdatesURL={#Site}/releases
VersionInfoVersion={#Version}
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.18362
; The folder page always shows, with the usual place filled in
DefaultDirName={autopf}\Cronolata
DisableDirPage=no
UsePreviousAppDir=yes
DisableWelcomePage=no
DisableProgramGroupPage=yes
DisableReadyPage=no
UninstallDisplayIcon={app}\cronolata.exe
UninstallDisplayName=Cronolata
CloseApplications=yes
OutputDir={#Source}\..
OutputBaseFilename=Cronolata-Setup
Compression=lzma2/max
SolidCompression=yes
; Looks: always dark, in the green of the Chrono-Tin
SetupIconFile=..\cronolata.ico
WizardStyle=modern dark hidebevels
WizardSizePercent=120
WizardImageFile=side.png
WizardSmallImageFile=small.png
WizardBackImageFile=back.png
WizardBackColor=#16211b
ShowLanguageDialog=auto
LanguageDetectionMethod=uilanguage

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "ptbr"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"

[Messages]
en.WelcomeLabel1=Welcome to Aurora Station
en.WelcomeLabel2=This will install [name/ver] on your computer.%n%nOne place, four eras, and a biscuit tin that jumps through time.%n%nThe game needs a graphics card with OpenGL 4.5.
en.FinishedHeadingLabel=The Chrono-Tin is ready
ptbr.WelcomeLabel1=Boas-vindas à Estação Aurora
ptbr.WelcomeLabel2=O instalador vai colocar o [name/ver] no seu computador.%n%nUm lugar, quatro épocas e uma lata de biscoitos que salta no tempo.%n%nO jogo precisa de uma placa de vídeo com OpenGL 4.5.
ptbr.FinishedHeadingLabel=A Crono-Lata está pronta

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "{#Source}\cronolata.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#Source}\licencas\*"; DestDir: "{app}\licencas"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\Cronolata"; Filename: "{app}\cronolata.exe"
Name: "{autodesktop}\Cronolata"; Filename: "{app}\cronolata.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\cronolata.exe"; Description: "{cm:LaunchProgram,Cronolata}"; Flags: nowait postinstall skipifsilent
