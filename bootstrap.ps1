$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
New-Item -Path 'deps' -ItemType Directory -Force | Out-Null
function Get-VerifiedFile([string]$Url, [string]$File, [string]$Sha256) {
    if (!(Test-Path -LiteralPath $File)) {
        curl.exe -fsSL --proto '=https' --proto-redir '=https' --retry 2 $Url -o $File
        if ($LASTEXITCODE) { throw "Download failed for $File" }
    }
    if ((Get-FileHash -LiteralPath $File -Algorithm SHA256).Hash -ne $Sha256) {
        throw "Unexpected SHA-256 for $File. Check the source before replacing this file."
    }
}
$base = 'https://github.com/ip7z/7zip/releases/download/26.06'
Get-VerifiedFile "$base/7z2606-x64.exe" 'deps/7z2606-x64.exe' '9B697F65ECC2D9B0152F5EE96D72DDE522A7827690349D9307935DACF40F42EC'
Get-VerifiedFile "$base/7z2606-src.7z" 'deps/7zip-source.7z' 'E0364D39E8208557D939472C9A12D02ED1C12F45CA402E3B408BCAA63B36DD93'
tar.exe -xf deps/7z2606-x64.exe -C deps 7z.dll 7z.exe License.txt
if ($LASTEXITCODE) { throw 'Windows tar could not extract the 7-Zip package' }
if ((Get-FileHash -LiteralPath 'deps/7z.dll').Hash -ne '500DB9EB17F3C21B729BA41DD02ECFE1823DA05028C7E4BA129084CC74CC364E') { throw 'Unexpected 7z.dll' }
& .\deps\7z.exe x .\deps\7zip-source.7z -odeps\headers '-ir!*.h' '-ir!DOC\*' -y
if ($LASTEXITCODE) { throw '7-Zip header extraction failed' }
& .\assets\icon.ps1
