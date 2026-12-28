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
Compress-Archive -LiteralPath 'assets\ZipSoft.txt' -DestinationPath 'build\ZipSoft.zip' -Force
Get-VerifiedFile 'https://raw.githubusercontent.com/jrsoftware/issrc/ca07b477ff65c0688714bd7b8179fbd2630183bf/Files/Languages/ChineseSimplified.isl' 'installer/ChineseSimplified.isl' 'E0B0B350E2245F3C5E65586DFE43D574F6E7F06F2261149ABA284954B3FC9A8D'
if (!$Iscc) {
    $Iscc = @("$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe", "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe") |
        Where-Object {Test-Path -LiteralPath $_} | Select-Object -First 1
}
if (!$Iscc) {throw 'Supply -Iscc with the path to the Inno Setup 6 compiler'}
& $Iscc '.\installer\ZipSoft.iss'
if ($LASTEXITCODE) {throw 'Installer build failed'}
& .\tests\installer.ps1
$version = (Get-Item -LiteralPath 'build\ZipSoft.exe').VersionInfo.ProductVersion
$setup = Get-Item -LiteralPath "dist\ZipSoft-$version-x64-Setup.exe"
$portable = Join-Path $setup.DirectoryName "ZipSoft-$version-x64-Portable.zip"
# Package only the runtime and redistribution notices, never the development tree.
$contents = [ordered]@{
    'ZipSoft.exe' = 'build\ZipSoft.exe'
    '7z.dll' = 'build\7z.dll'
    'licenses/ZipSoft.txt' = 'LICENSE'
    'licenses/THIRD_PARTY.md' = 'THIRD_PARTY.md'
    'licenses/7zip.txt' = 'deps\License.txt'
    'licenses/LGPL-2.1.txt' = 'deps\headers\DOC\copying.txt'
    'licenses/unRarLicense.txt' = 'deps\headers\DOC\unRarLicense.txt'
    'licenses/7zip-source.7z' = 'deps\7zip-source.7z'
}
$temporary = Join-Path $setup.DirectoryName ("portable-" + [guid]::NewGuid().ToString('N') + '.tmp')
$zip = [IO.Compression.ZipFile]::Open($temporary, [IO.Compression.ZipArchiveMode]::Create)
try {
    foreach ($entry in $contents.GetEnumerator()) {
        $source = Join-Path $PSScriptRoot $entry.Value
        [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $source, ('ZipSoft/' + $entry.Key)) | Out-Null
    }
} finally { $zip.Dispose() }
& .\deps\7z.exe t -tzip $temporary
if ($LASTEXITCODE) { throw 'Portable archive integrity test failed' }
[IO.File]::Move($temporary, $portable, $true)
foreach ($artifact in @($setup, (Get-Item -LiteralPath $portable))) {
    $sha = (Get-FileHash -LiteralPath $artifact.FullName -Algorithm SHA256).Hash
    [IO.File]::WriteAllText(($artifact.FullName + '.sha256'), ($sha + '  ' + $artifact.Name + [char]10), [Text.Encoding]::ASCII)
    Write-Output "$($artifact.Name)  $sha"
}
