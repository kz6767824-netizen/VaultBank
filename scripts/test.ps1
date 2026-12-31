param([ValidateSet('Release','Debug')]$Config='Release')
& "$PSScriptRoot/build.ps1" $Config
ctest --test-dir "$(Split-Path $PSScriptRoot)/build-$Config" --output-on-failure
if($LASTEXITCODE){throw 'Test failure'}
