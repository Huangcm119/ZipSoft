# Building ZipSoft 0.1.2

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
| `build/check_associations.exe` | Validate the format list and query effective file handlers without changing them |
| `dist/ZipSoft-0.1.2-x64-Setup.exe` | Per-user offline installer with desktop and Explorer options |
| `dist/ZipSoft-0.1.2-x64-Portable.zip` | Unpack the entire directory and run ZipSoft.exe |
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
- `CMakeLists.txt` generates `formats.hpp` and `formats.iss` from shared extension lists. `src/associations.hpp` uses the [effective handler query](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-iapplicationassociationregistration-querycurrentdefault) and the [Default Apps settings URI](https://learn.microsoft.com/en-us/windows/apps/develop/launch/launch-default-apps-settings). [Windows requires system UI confirmation](https://learn.microsoft.com/en-us/windows/apps/develop/windows-integration/default-apps-platform) to change a default.
- `tests/installer.ps1` checks the expanded Inno Setup registrations at packaging time. Test `ZipSoft.exe --extract-here "C:\test folder\sample.zip"` on an archive in a scratch folder. Expect its contents beside the archive, automatic renaming on conflicts and no main window after completion.
- `installer/` contains the setup project and per-user registrations. Only the application's own keys and named values are removed during uninstall.

## Published packages

The [release branch](https://github.com/Huangcm119/ZipSoft/tree/release/packages) contains packages under `packages/<version>/`. The `main` branch contains the sources. Use the checksums beside the published files to check downloads. New local builds may have different hashes due to build timestamps.

```powershell
Get-FileHash -Algorithm SHA256 .\ZipSoft-0.1.2-x64-Setup.exe
Get-Content .\ZipSoft-0.1.2-x64-Setup.exe.sha256
```

See [third-party notices](../THIRD_PARTY.md) before redistributing builds. Keep private archives, credentials and passwords out of Git.
