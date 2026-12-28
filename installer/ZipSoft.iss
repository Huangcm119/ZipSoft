#define Version "0.1.1"
[Setup]
AppId={{8FE27ED3-708A-4AA8-9FE1-67194AE73612}
AppName=ZipSoft
AppVersion={#Version}
AppVerName=ZipSoft {#Version}
AppPublisher=ZipSoft contributors
AppPublisherURL=https://github.com/Huangcm119/ZipSoft
AppSupportURL=https://github.com/Huangcm119/ZipSoft/issues
DefaultDirName={localappdata}\Programs\ZipSoft
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763
OutputDir=..\dist
OutputBaseFilename=ZipSoft-{#Version}-x64-Setup
SetupIconFile=..\assets\zipsoft.ico
UninstallDisplayIcon={app}\ZipSoft.exe
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
DisableProgramGroupPage=yes
DisableWelcomePage=no
DisableDirPage=no
ChangesAssociations=yes
CloseApplications=yes
RestartApplications=no
VersionInfoVersion={#Version}.0
VersionInfoDescription=ZipSoft 压缩文件管理器安装程序
VersionInfoProductName=ZipSoft
VersionInfoCompany=ZipSoft contributors

[Languages]
Name: "zh"; MessagesFile: "ChineseSimplified.isl"

[Files]
Source: "..\build\ZipSoft.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\build\7z.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}\licenses"; DestName: "ZipSoft.txt"; Flags: ignoreversion
Source: "..\THIRD_PARTY.md"; DestDir: "{app}\licenses"; Flags: ignoreversion
Source: "..\deps\License.txt"; DestDir: "{app}\licenses"; DestName: "7zip.txt"; Flags: ignoreversion
Source: "..\deps\headers\DOC\copying.txt"; DestDir: "{app}\licenses"; DestName: "LGPL-2.1.txt"; Flags: ignoreversion
Source: "..\deps\headers\DOC\unRarLicense.txt"; DestDir: "{app}\licenses"; Flags: ignoreversion
Source: "..\deps\7zip-source.7z"; DestDir: "{app}\licenses"; Flags: ignoreversion

[Tasks]
Name: "desktopicon"; Description: "创建桌面快捷方式"; GroupDescription: "快捷方式"; Flags: unchecked
Name: "explorer"; Description: "在经典右键菜单中添加“解压到当前目录”、智能解压和压缩命令"; GroupDescription: "资源管理器"

[Icons]
Name: "{userprograms}\ZipSoft"; Filename: "{app}\ZipSoft.exe"
Name: "{userdesktop}\ZipSoft"; Filename: "{app}\ZipSoft.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\ZipSoft.exe"; Description: "启动 ZipSoft"; Flags: nowait postinstall skipifsilent
Filename: "{app}\ZipSoft.exe"; Parameters: "--setup-associations"; Description: "如需确认默认打开方式，自动打开 Windows 设置"; Flags: nowait postinstall skipifsilent

#include "associations.iss"

; Test the expanded registry and command lines without touching the user's shell.
#expr SaveToFile(AddBackslash(SourcePath) + "..\build\setup-expanded.iss")
