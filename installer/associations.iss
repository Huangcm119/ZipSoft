[Registry]
Root: HKCU; Subkey: "Software\ZipSoft"; Flags: uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\ZipSoft\Capabilities"; ValueType: string; ValueName: "ApplicationName"; ValueData: "ZipSoft"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\ZipSoft\Capabilities"; ValueType: string; ValueName: "ApplicationDescription"; ValueData: "浏览、创建和解压压缩文件"
Root: HKCU; Subkey: "Software\ZipSoft\Capabilities"; ValueType: string; ValueName: "ApplicationIcon"; ValueData: """{app}\ZipSoft.exe"",0"
Root: HKCU; Subkey: "Software\RegisteredApplications"; ValueType: string; ValueName: "ZipSoft"; ValueData: "Software\ZipSoft\Capabilities"; Flags: uninsdeletevalue
Root: HKCU; Subkey: "Software\Classes\Applications\ZipSoft.exe"; ValueType: string; ValueName: "FriendlyAppName"; ValueData: "ZipSoft"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\Applications\ZipSoft.exe\shell\open\command"; ValueType: string; ValueData: """{app}\ZipSoft.exe"" --open ""%1"""

; Only remove our own named value from each shared OpenWithProgids key.
#dim public ZipSoftExt[14]
#expr ZipSoftExt[0] = "zip"
#expr ZipSoftExt[1] = "7z"
#expr ZipSoftExt[2] = "rar"
#expr ZipSoftExt[3] = "zipx"
#expr ZipSoftExt[4] = "tar"
#expr ZipSoftExt[5] = "gz"
#expr ZipSoftExt[6] = "tgz"
#expr ZipSoftExt[7] = "bz2"
#expr ZipSoftExt[8] = "tbz2"
#expr ZipSoftExt[9] = "xz"
#expr ZipSoftExt[10] = "txz"
#expr ZipSoftExt[11] = "zst"
#expr ZipSoftExt[12] = "cab"
#expr ZipSoftExt[13] = "lzh"
#define public ZipSoftI
#sub ZipSoftRegisterFormat
  #define ExtName ZipSoftExt[ZipSoftI]
Root: HKCU; Subkey: "Software\Classes\ZipSoft.{#ExtName}"; ValueType: string; ValueData: "ZipSoft {#ExtName} 压缩文件"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\ZipSoft.{#ExtName}\DefaultIcon"; ValueType: string; ValueData: """{app}\ZipSoft.exe"",0"
Root: HKCU; Subkey: "Software\Classes\ZipSoft.{#ExtName}\shell\open\command"; ValueType: string; ValueData: """{app}\ZipSoft.exe"" --open ""%1"""
Root: HKCU; Subkey: "Software\Classes\.{#ExtName}\OpenWithProgids"; ValueType: string; ValueName: "ZipSoft.{#ExtName}"; ValueData: ""; Flags: uninsdeletevalue
Root: HKCU; Subkey: "Software\Classes\Applications\ZipSoft.exe\SupportedTypes"; ValueType: string; ValueName: ".{#ExtName}"; ValueData: ""
Root: HKCU; Subkey: "Software\ZipSoft\Capabilities\FileAssociations"; ValueType: string; ValueName: ".{#ExtName}"; ValueData: "ZipSoft.{#ExtName}"
Root: HKCU; Subkey: "Software\Classes\SystemFileAssociations\.{#ExtName}\shell\ZipSoft.ExtractSmart"; ValueType: string; ValueName: "MUIVerb"; ValueData: "用 ZipSoft 智能解压"; Flags: uninsdeletekey; Tasks: explorer
Root: HKCU; Subkey: "Software\Classes\SystemFileAssociations\.{#ExtName}\shell\ZipSoft.Extract"; ValueType: string; ValueName: "MUIVerb"; ValueData: "用 ZipSoft 解压到…"; Flags: uninsdeletekey; Tasks: explorer
Root: HKCU; Subkey: "Software\Classes\SystemFileAssociations\.{#ExtName}\shell\ZipSoft.ExtractSmart"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Single"; Tasks: explorer
Root: HKCU; Subkey: "Software\Classes\SystemFileAssociations\.{#ExtName}\shell\ZipSoft.Extract"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Single"; Tasks: explorer
Root: HKCU; Subkey: "Software\Classes\SystemFileAssociations\.{#ExtName}\shell\ZipSoft.ExtractSmart\command"; ValueType: string; ValueData: """{app}\ZipSoft.exe"" --extract-smart ""%1"""; Tasks: explorer
Root: HKCU; Subkey: "Software\Classes\SystemFileAssociations\.{#ExtName}\shell\ZipSoft.Extract\command"; ValueType: string; ValueData: """{app}\ZipSoft.exe"" --extract ""%1"""; Tasks: explorer
#endsub
#for {ZipSoftI = 0; ZipSoftI < DimOf(ZipSoftExt); ZipSoftI++} ZipSoftRegisterFormat

; The first version handles one file or one directory per invocation.
#dim public ZipSoftItem[2]
#expr ZipSoftItem[0] = "*"
#expr ZipSoftItem[1] = "Directory"
#sub ZipSoftRegisterAdd
  #define ItemName ZipSoftItem[ZipSoftI]
Root: HKCU; Subkey: "Software\Classes\{#ItemName}\shell\ZipSoft.Add"; ValueType: string; ValueName: "MUIVerb"; ValueData: "用 ZipSoft 创建压缩包…"; Flags: uninsdeletekey; Tasks: explorer
Root: HKCU; Subkey: "Software\Classes\{#ItemName}\shell\ZipSoft.Add"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Single"; Tasks: explorer
Root: HKCU; Subkey: "Software\Classes\{#ItemName}\shell\ZipSoft.Add\command"; ValueType: string; ValueData: """{app}\ZipSoft.exe"" --add ""%1"""; Tasks: explorer
#endsub
#for {ZipSoftI = 0; ZipSoftI < DimOf(ZipSoftItem); ZipSoftI++} ZipSoftRegisterAdd

[Run]
Filename: "ms-settings:defaultapps?registeredAppUser=ZipSoft"; Description: "打开 Windows 默认应用设置，选择由 ZipSoft 打开的格式"; Flags: postinstall unchecked nowait shellexec skipifsilent
