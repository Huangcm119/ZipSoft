# Building ZipSoft 0.1.0

Use a Windows x64 machine. The tested toolchain is MinGW-w64 GCC 16.2 (UCRT, POSIX threads), CMake 4.4, Ninja, PowerShell 7 and Inno Setup 6.7.3. Building the desktop program needs no Visual Studio installation. Make sure `g++.exe`, `windres.exe`, `cmake.exe`, `ctest.exe`, `ninja.exe`, `curl.exe` and Windows `tar.exe` are on PATH.

```powershell
git clone https://github.com/Huangcm119/ZipSoft.git
Set-Location ZipSoft
.\build.ps1
# Optional, requires Inno Setup 6
.\build.ps1 -Package
```

To specify an alternate compiler path use `-Package -Iscc 'C:\path\to\ISCC.exe'`. The build script checks dependency SHA-256 hashes, extracts 7-Zip without installing it, generates the icon, builds in Release mode and runs CTest. Packaging also retrieves the pinned Simplified Chinese installer translation from Inno Setup.

| Output | Purpose |
| --- | --- |
| `build/ZipSoft.exe` and `build/7z.dll` | Keep together when running from the build folder |
| `build/check_engine.exe` | Archive round trips, negative cases and ZIP editing tests |
| `dist/ZipSoft-0.1.0-x64-Setup.exe` | Per-user offline installer with desktop and Explorer options |
| `dist/*.sha256` | Checksum of that particular build |

The first build requires network access. For offline rebuilds preserve the verified files listed by `bootstrap.ps1` and the optional `installer/ChineseSimplified.isl`. Installation and use are offline. The main UI currently uses Simplified Chinese.

## Testing

```powershell
ctest.exe --test-dir build --output-on-failure
.\build\ZipSoft.exe --open 'D:\samples\example.zip'
```

The engine suite creates isolated test folders under the current user's temporary directory. Additional test arguments should be paths to small, trusted, unencrypted archive samples. Tests may extract every member. To check the UI, create a ZIP with Unicode filenames, search for a nested file, extract just that item and compare the output to the input. Test the installer on a disposable Windows account before changing any default associations.

## Code map

- `src/engine.cpp` wraps the 7-Zip COM-style archive interfaces, file streams, extraction policy and ZIP updates.
- `src/main.cpp`, `dialogs.hpp` and `paint.hpp` implement the desktop UI. Compression and extraction run on a worker thread in the same process.
- `src/app.rc` defines menus, dialogs, shortcuts and metadata. `assets/icon.ps1` renders the app icon.
- `installer/` contains the setup project and per-user registrations. Only the application's own keys and named values are removed during uninstall.

See [third-party notices](../THIRD_PARTY.md) before redistributing builds. Never commit private archives, generated installations, credentials or passwords.
