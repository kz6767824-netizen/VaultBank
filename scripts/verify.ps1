$ErrorActionPreference='Stop'
$dist=Join-Path (Split-Path $PSScriptRoot) dist
Add-Type -AssemblyName System.IO.Compression.FileSystem
foreach($name in 'Source','Windows-Release'){
    $zip=Join-Path $dist "VaultBank-$name.zip"
    if ((Get-FileHash $zip).Hash -ne ((Get-Content "$zip.sha256" -Raw) -split ' ')[0]) { throw "Checksum mismatch $name" }
    $out=Join-Path $dist ("clean extraction " + [guid]::NewGuid().ToString())
    [IO.Compression.ZipFile]::ExtractToDirectory($zip,$out)
    Get-FileHash $zip | Format-List
    if($name -eq 'Source'){
        & "$out/scripts/test.ps1" Release
    } else {
        $result="11`n`n0" | & "$out/VaultBank.exe" --demo --no-color
        if($LASTEXITCODE -or !(($result -join ' ') -match 'RECONCILED\s+281\s+50')){throw 'Packaged demo failed'}
        Write-Output 'Windows demo verified'
    }
}
