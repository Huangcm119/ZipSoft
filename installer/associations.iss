[Registry]
Root: HKCU; Subkey: "Software\ZipSoft"; Flags: uninsdeletekeyifempty
Root: HKCU; Subkey: "Software\ZipSoft\Capabilities"; ValueType: string; ValueName: "ApplicationName"; ValueData: "ZipSoft"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\ZipSoft\Capabilities"; ValueType: string; ValueName: "ApplicationDescription"; ValueData: "浏览、创建和解压压缩文件"
Root: HKCU; Subkey: "Software\ZipSoft\Capabilities"; ValueType: string; ValueName: "ApplicationIcon"; ValueData: """{app}\ZipSoft.exe"",0"
Root: HKCU; Subkey: "Software\RegisteredApplications"; ValueType: string; ValueName: "ZipSoft"; ValueData: "Software\ZipSoft\Capabilities"; Flags: uninsdeletevalue
Root: HKCU; Subkey: "Software\Classes\Applications\ZipSoft.exe"; ValueType: string; ValueName: "FriendlyAppName"; ValueData: "ZipSoft"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\Applications\ZipSoft.exe\shell\open\command"; ValueType: string; ValueData: """{app}\ZipSoft.exe"" --open ""%1"""

; Only remove our own named value from each shared OpenWithProgids key.
#include "..\build\formats.iss"
#dim public ZipSoftVerbs[3]
#dim public ZipSoftLabels[3]
#dim public ZipSoftArgs[3]
#expr ZipSoftVerbs[0] = "ExtractHere"
#expr ZipSoftVerbs[1] = "ExtractSmart"
#expr ZipSoftVerbs[2] = "Extract"
#expr ZipSoftLabels[0] = "用 ZipSoft 解压到当前目录"
#expr ZipSoftLabels[1] = "用 ZipSoft 智能解压"
#expr ZipSoftLabels[2] = "用 ZipSoft 解压到…"
#expr ZipSoftArgs[0] = "--extract-here"
#expr ZipSoftArgs[1] = "--extract-smart"
#expr ZipSoftArgs[2] = "--extract"
#define public ZipSoftI
#define public ZipSoftJ
#sub ZipSoftRegisterVerb
  #define VerbKey "Software\Classes\SystemFileAssociations\." + ZipSoftExt[ZipSoftI] + "\shell\ZipSoft." + ZipSoftVerbs[ZipSoftJ]
Root: HKCU; Subkey: "{#VerbKey}"; ValueType: string; ValueName: "MUIVerb"; ValueData: "{#ZipSoftLabels[ZipSoftJ]}"; Flags: uninsdeletekey; Tasks: explorer
Root: HKCU; Subkey: "{#VerbKey}"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\ZipSoft.exe"",0"; Tasks: explorer
Root: HKCU; Subkey: "{#VerbKey}"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Single"; Tasks: explorer
Root: HKCU; Subkey: "{#VerbKey}\command"; ValueType: string; ValueData: """{app}\ZipSoft.exe"" {#ZipSoftArgs[ZipSoftJ]} ""%1"""; Tasks: explorer
#endsub
#sub ZipSoftRegisterFormat
  #define ExtName ZipSoftExt[ZipSoftI]
Root: HKCU; Subkey: "Software\Classes\ZipSoft.{#ExtName}"; ValueType: string; ValueData: "ZipSoft {#ExtName} 压缩文件"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\ZipSoft.{#ExtName}\DefaultIcon"; ValueType: string; ValueData: """{app}\ZipSoft.exe"",0"
Root: HKCU; Subkey: "Software\Classes\ZipSoft.{#ExtName}\shell\open\command"; ValueType: string; ValueData: """{app}\ZipSoft.exe"" --open ""%1"""
Root: HKCU; Subkey: "Software\Classes\.{#ExtName}\OpenWithProgids"; ValueType: string; ValueName: "ZipSoft.{#ExtName}"; ValueData: ""; Flags: uninsdeletevalue
Root: HKCU; Subkey: "Software\Classes\Applications\ZipSoft.exe\SupportedTypes"; ValueType: string; ValueName: ".{#ExtName}"; ValueData: ""
Root: HKCU; Subkey: "Software\ZipSoft\Capabilities\FileAssociations"; ValueType: string; ValueName: ".{#ExtName}"; ValueData: "ZipSoft.{#ExtName}"
  #for {ZipSoftJ = 0; ZipSoftJ < DimOf(ZipSoftVerbs); ZipSoftJ++} ZipSoftRegisterVerb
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
