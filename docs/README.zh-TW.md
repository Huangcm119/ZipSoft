# ZipSoft 0.1.2

[简体中文](../README.md) · [English](README.en.md) · **繁體中文** · [日本語](README.ja.md) · [한국어](README.ko.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português](README.pt-BR.md) · [Русский](README.ru.md) · [हिन्दी](README.hi.md) · [العربية](README.ar.md)

**Windows x64 · 測試版 · 簡體中文介面**

ZipSoft 是使用 C++20 與 Win32 開發的輕量壓縮工具。可離線操作，無廣告、帳號、訂閱或常駐服務。

## 下載 · Windows x64 · 0.1.2

| 版本 | 使用方式 | 校驗檔 |
| --- | --- | --- |
| **[安裝版 · EXE · 4.51 MiB](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Setup.exe)** | 支援檔案關聯及檔案總管右鍵選單。 | [SHA-256](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Setup.exe.sha256) |
| **[可攜版 · 2.92 MiB](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Portable.zip)** | 完整解壓縮後執行 `ZipSoft\ZipSoft.exe`。 | [SHA-256](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Portable.zip.sha256) |

[所有版本](https://github.com/Huangcm119/ZipSoft/tree/release/packages) · 安裝程式與應用程式均未簽章。

## 常用操作

- 將壓縮檔拖入視窗，或按 `Ctrl+O` 開啟。按 `Ctrl+F` 搜尋整個壓縮檔，按 `Esc` 清除搜尋。
- 按 `Ctrl+N` 建立 ZIP 或 7z。兩者都可設定 AES-256 密碼，7z 另支援分割檔與檔名加密。
- 選取項目後按 `Ctrl+E` 解壓縮。遇到同名檔案時預設重新命名。智慧解壓縮會在最上層有多個分散項目時建立資料夾。
- 一般 ZIP 可用 `Ins` 新增、`F2` 重新命名、`Del` 刪除。加密、有註解、分割或手動指定編碼的壓縮檔僅供讀取。
- 按 `Ctrl+T` 檢查完整性。程式不會掃描惡意軟體。ZIP 與 TAR 檔名亂碼可嘗試 Big5、GBK 或 UTF-8。

支援讀取 RAR、RAR5、TAR、TGZ、TBZ2、TXZ、GZ、XZ、ISO、CAB、LZH 和部分 ZIPX。分割檔放在同一個資料夾，開啟 `.7z.001` 或標準分割 ZIP 的最後一個 `.zip`。

## 建置與安裝

安裝時會自動將 31 種副檔名註冊至「開啟檔案」的應用程式清單，必要時開啟 Windows 設定供您確認預設程式。從傳統右鍵選單選取「用 ZipSoft 解压到当前目录」，即可解壓縮至封存檔所在的資料夾，遇到同名檔案時會自動重新命名。

依照[建置指南](BUILD.md)執行 `.\build.ps1 -Package`，在 `dist` 找到未簽章的安裝程式。僅為目前使用者安裝。Windows 11 的傳統右鍵選單可能位於「顯示其他選項」，預設應用程式需要自行確認。

目前只有說明文件提供多種語言。從視窗拖出檔案僅支援未加密且合計不超過 512 MiB 的選取範圍。開啟文件會產生暫存副本，修改不會寫回壓縮檔。請備份重要檔案，並在[問題追蹤](https://github.com/Huangcm119/ZipSoft/issues)回報錯誤時移除私人資料。

專案原始碼採用 [MIT 授權](../LICENSE)。7-Zip 26.06 另有 LGPL、BSD 與 unRAR 附加條款，安裝程式含對應原始碼與[第三方授權資訊](../THIRD_PARTY.md)。
