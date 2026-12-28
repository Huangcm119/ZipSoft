#define Version "0.1.2"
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
Source: "..\build\ZipSoft.zip"; DestDir: "{app}"; Flags: ignoreversion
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
Filename: "{app}\ZipSoft.exe"; Description: "启动 ZipSoft"; Check: ShowLaunch; Flags: nowait postinstall skipifsilent
Filename: "{app}\ZipSoft.exe"; Parameters: "--setup-associations"; Description: "打开 Windows 设置，确认其余压缩格式的默认应用"; Check: ShowSettings; Flags: nowait postinstall skipifsilent
Filename: "{app}\ZipSoft.exe"; Parameters: "--confirm-zip"; Description: "用系统打开示例 ZIP，请选 ZipSoft 并点“始终”"; Check: ShowZipPicker; Flags: nowait postinstall skipifsilent

#include "associations.iss"

[Code]
var
  AssociationPlan: Integer;

procedure CurStepChanged(CurStep: TSetupStep);
var
  ResultCode: Integer;
begin
  if (CurStep = ssPostInstall) and not WizardSilent then
  begin
    AssociationPlan := 10;
    if Exec(ExpandConstant('{app}\ZipSoft.exe'), '--association-plan', '',
            SW_HIDE, ewWaitUntilTerminated, ResultCode) then
      if (ResultCode = 0) or (ResultCode = 11) then
        AssociationPlan := ResultCode;
    Log(Format('ZipSoft association plan %d', [AssociationPlan]));
  end;
end;

function ShowLaunch: Boolean;
begin
  Result := AssociationPlan <> 11;
end;

function ShowSettings: Boolean;
begin
  Result := AssociationPlan = 10;
end;

function ShowZipPicker: Boolean;
begin
  Result := AssociationPlan = 11;
end;

// Test the expanded registry and command lines without touching the user's shell.
#expr SaveToFile(AddBackslash(SourcePath) + "..\build\setup-expanded.iss")
