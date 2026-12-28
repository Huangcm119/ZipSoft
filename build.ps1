param([switch]$Package, [string]$Iscc)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
. .\bootstrap.ps1
cmake.exe -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE) {throw 'CMake configuration failed'}
cmake.exe --build build --parallel 3
if ($LASTEXITCODE) {throw 'Build failed'}
ctest.exe --test-dir build --output-on-failure
if ($LASTEXITCODE) {throw 'Engine checks failed'}
if (!$Package) {return}
Get-VerifiedFile 'https://raw.githubusercontent.com/jrsoftware/issrc/ca07b477ff65c0688714bd7b8179fbd2630183bf/Files/Languages/ChineseSimplified.isl' 'installer/ChineseSimplified.isl' 'E0B0B350E2245F3C5E65586DFE43D574F6E7F06F2261149ABA284954B3FC9A8D'
if (!$Iscc) {
    $Iscc = @("$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe", "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe") |
        Where-Object {Test-Path -LiteralPath $_} | Select-Object -First 1
}
if (!$Iscc) {throw 'Supply -Iscc with the path to the Inno Setup 6 compiler'}
& $Iscc '.\installer\ZipSoft.iss'
if ($LASTEXITCODE) {throw 'Installer build failed'}
& .\tests\installer.ps1
$setup = Get-Item -LiteralPath 'dist\ZipSoft-0.1.1-x64-Setup.exe'
$sha = (Get-FileHash -LiteralPath $setup.FullName -Algorithm SHA256).Hash
[IO.File]::WriteAllText(($setup.FullName + '.sha256'), ($sha + '  ' + $setup.Name + [Environment]::NewLine), [Text.Encoding]::ASCII)
Write-Output "$($setup.Name)  $sha"
