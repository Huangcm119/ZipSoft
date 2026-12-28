$ErrorActionPreference = 'Stop'
$build = Join-Path $PSScriptRoot '..\build'
$script = [IO.File]::ReadAllText((Join-Path $build 'setup-expanded.iss'))
$types = [regex]::Matches([IO.File]::ReadAllText((Join-Path $build 'formats.hpp')), '\*\.([a-z0-9]+)')
if (!$types.Count -or $script.Contains('UserChoice')) { throw 'Invalid file associations' }
if ($script -notmatch '(?m)^Filename: .*--setup-associations.*Flags: nowait postinstall skipifsilent\s*$') {
    throw 'The finish page must offer default-app confirmation and skip it on silent installs'
}
$verbs = @{ExtractHere='--extract-here'; ExtractSmart='--extract-smart'; Extract='--extract'}
foreach ($type in $types) {
    $ext = $type.Groups[1].Value
    foreach ($entry in @(
        ('FileAssociations"; ValueType: string; ValueName: ".'+$ext+'"; ValueData: "ZipSoft.'+$ext+'"'),
        ('\.'+$ext+'\OpenWithProgids"; ValueType: string; ValueName: "ZipSoft.'+$ext+'"; ValueData: ""; Flags: uninsdeletevalue'),
        ('\ZipSoft.'+$ext+'\shell\open\command"; ValueType: string; ValueData: """{app}\ZipSoft.exe"" --open ""%1"""')
    )) {
        if (!$script.Contains($entry)) { throw "Missing registration for .$ext $entry" }
    }
    foreach ($item in $verbs.GetEnumerator()) {
        $base = 'Root: HKCU; Subkey: "Software\Classes\SystemFileAssociations\.'+$ext+'\shell\ZipSoft.'+$item.Key
        $command = $base+'\command"; ValueType: string; ValueData: """{app}\ZipSoft.exe"" '+$item.Value+' ""%1"""; Tasks: explorer'
        $label = [regex]::Escape($base+'"; ValueType: string; ValueName: "MUIVerb";')+'.+Flags: uninsdeletekey; Tasks: explorer'
        if (!$script.Contains($command) -or $script -notmatch $label) { throw "Missing Explorer command $command" }
    }
}
Write-Output "Verified $($types.Count) file associations and $($types.Count * $verbs.Count) Explorer extraction commands."
