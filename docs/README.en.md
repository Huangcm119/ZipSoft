# ZipSoft 0.1.1

[简体中文](../README.md) · **English** · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português](README.pt-BR.md) · [Русский](README.ru.md) · [हिन्दी](README.hi.md) · [العربية](README.ar.md)

**Windows x64 · Test build · Simplified Chinese interface**

ZipSoft is a small, native C++20 and Win32 archive manager. It works offline without ads, accounts, subscriptions or background services. It is independent of other archiver vendors.

## Everyday use

| Action | How |
| --- | --- |
| Open and search | Drop an archive into the window or press `Ctrl+O`. Double-click a folder to enter it. Press `Backspace` to go up, `Ctrl+F` to search the entire archive and `Esc` to clear the search. |
| Create | Press `Ctrl+N` or drop files and folders. Choose ZIP or 7z, compression level and optional AES-256 password protection. 7z also offers split volumes and encrypted filenames. |
| Extract | Select items, then press `Ctrl+E`. Clear the selection option to extract everything. Name collisions are resolved by renaming by default. |
| Smart extraction | Extract the whole archive next to the original. A single file or shared root stays as is. Loose entries get a dedicated folder. |
| Edit an ordinary ZIP | Use `Ins`, `F2` and `Del` to add, rename and delete. A replacement is tested before it takes the original's place. Encrypted, split and commented archives and those with a manual encoding override are read-only. |
| Fix garbled names | Use the encoding control for ZIP and TAR. Choices include UTF-8, GBK, Big5, Japanese and Korean. |
| Verify | Press `Ctrl+T` to test archive integrity. There is no malware scanner. |

Read support includes ZIP, 7z, RAR, RAR5, TAR, TGZ, TBZ2, TXZ, GZ, XZ, some ZIPX methods, ISO, CAB and LZH. Keep all volumes together. Open the first `.7z.001` or the final `.zip` of a standard split ZIP.

## Build and install

Follow the [Windows build guide](BUILD.md). With MinGW-w64, CMake, Ninja and Inno Setup 6, run the following command in PowerShell.

```powershell
.\build.ps1 -Package
```

The unsigned installer in `dist` installs for the current user and can update 0.1.0 in place. Running `ZipSoft.exe` beside `7z.dll` without setup leaves Explorer unchanged.

### File associations and Explorer commands

Setup automatically registers all 31 file extensions in the Open dialog as “Open with” choices. Leave the finish-page option checked to open Windows Default Apps if any of the 19 regular archive types still need confirmation. The other 12 formats include installers, disk images and comics. They do not trigger the prompt. Select the defaults you want in Windows. If the page does not open directly, search for ZipSoft in Default Apps. Silent installs skip this prompt.

In ZipSoft, go to **选项 → 查看文件关联状态** to check effective associations or **选项 → 默认打开方式** to change them in Windows. The classic Explorer menu is enabled by default and works even if another app handles double-clicks. Right-click one archive and choose **用 ZipSoft 解压到当前目录** to extract beside the archive, preserving internal folders and renaming conflicts. The progress window closes automatically. Windows 11 may put this command under “Show more options”.

## Test build limitations

- Tested on Windows 11 x64. Only the documentation is multilingual. The Explorer commands handle one selected item. Drag multiple inputs to the app.
- Dragging items out uses temporary space and supports unencrypted selections up to 512 MiB. Opening a document may leave a temporary copy. Edits to that copy do not update the archive.
- Extraction skips recognized links and restricted paths. Completed files can remain after cancellation. Inner TAR streams are limited to 64 GiB or half the available temporary space, whichever is less.
- RAR is read-only. There is no creation of ISO images, standard split ZIPs or self-extracting programs, and no repair tool. Keep backups of important data.

Report problems in [Issues](https://github.com/Huangcm119/ZipSoft/issues) with your Windows version, format and steps. Do not post passwords or private data.

## License

ZipSoft's own code and icon generator use the [MIT license](../LICENSE). The separate 7-Zip 26.06 library has LGPL, BSD and additional unRAR terms. The installer includes its corresponding source and notices. See [third-party software](../THIRD_PARTY.md).
