# Third-party software in ZipSoft 0.1.2

The MIT license in this repository covers ZipSoft's own source and artwork. It does not replace the licenses of other projects.

## 7-Zip 26.06

ZipSoft loads an unmodified, replaceable copy of the 64-bit `7z.dll` from [7-Zip](https://www.7-zip.org/), copyright © 1999–2026 Igor Pavlov. Its components use GNU LGPL 2.1 or later, BSD 2-clause, BSD 3-clause and the additional unRAR restriction. The RAR decoder may not be used to recreate the proprietary RAR compression algorithm. ZipSoft does not write RAR files.

Both the installer and the portable ZIP include the corresponding source archive `licenses/7zip-source.7z`, the original notices `licenses/7zip.txt` and `licenses/unRarLicense.txt`, and the LGPL text `licenses/LGPL-2.1.txt`. The same [upstream release](https://github.com/ip7z/7zip/releases/tag/26.06) supplies the headers used at build time. The DLL can be replaced with a compatible build. No restriction on debugging modifications to the library is imposed by ZipSoft.

## Build and packaging

The Windows build uses MinGW-w64 and GCC. GCC runtime components are covered by their own licenses, including the [GCC Runtime Library Exception](https://www.gnu.org/licenses/gcc-exception-3.1.html). Windows components such as GDI+ and common controls are provided by the OS.

The installer uses [Inno Setup](https://jrsoftware.org/isinfo.php) and [Simplified Chinese messages](https://github.com/jrsoftware/issrc/blob/main/Files/Languages/ChineseSimplified.isl) maintained by Zhenghan Yang. The build downloads the messages separately.

ZipSoft is an independent application. It does not include code, artwork or installers from Bandizip or WinRAR.
