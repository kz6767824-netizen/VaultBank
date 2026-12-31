$exe="$(Split-Path $PSScriptRoot)/build-Release/VaultBank.exe"
if(!(Test-Path $exe)){ & "$PSScriptRoot/build.ps1" }
& $exe @args
if($LASTEXITCODE){throw 'VaultBank exited with an error'}
