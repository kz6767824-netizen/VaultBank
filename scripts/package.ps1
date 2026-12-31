$ErrorActionPreference='Stop'
Push-Location (Split-Path $PSScriptRoot)
try {
    & ./scripts/test.ps1 Release
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $dist=(New-Item -ItemType Directory -Force dist).FullName
    function Write-VaultPackage($name,$paths){
        $stage=Join-Path $dist ([guid]::NewGuid().ToString())
        New-Item -ItemType Directory $stage | Out-Null
        foreach($item in $paths){ Copy-Item -LiteralPath $item -Destination $stage -Recurse }
        $zip=Join-Path $dist "VaultBank-$name.zip"
        [IO.Compression.ZipFile]::CreateFromDirectory($stage,"$stage.zip")
        Move-Item -LiteralPath "$stage.zip" -Destination $zip -Force
        Get-Item $zip | Select-Object Name,Length
        $hash=(Get-FileHash -Algorithm SHA256 $zip).Hash
        "$hash  VaultBank-$name.zip" | Set-Content "$zip.sha256" -Encoding ascii
    }
    Write-VaultPackage Source @('CMakeLists.txt','CMakePresets.json','README.md','.gitignore','docs','include','src','scripts','samples','tests')
    Write-VaultPackage Windows-Release @('build-Release/VaultBank.exe','docs/QUICK_START.md','docs/STORAGE.md','docs/DEMO_SCRIPT.md','docs/USER_GUIDE.md')
    Get-Content "$dist/VaultBank-Source.zip.sha256","$dist/VaultBank-Windows-Release.zip.sha256" | Set-Content "$dist/SHA256SUMS.txt" -Encoding ascii
} finally { Pop-Location }
