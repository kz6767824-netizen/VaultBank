param([ValidateSet('Release','Debug')]$Config='Release')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot
$vswhere="${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if(Test-Path $vswhere){
    $vs=& $vswhere -products * -latest -all -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    if($vs){
        $bin="$vs\Common7\IDE\CommonExtensions\Microsoft\CMake"
        $env:Path="$bin\CMake\bin;$bin\Ninja;$env:Path"
        $dev="$vs\Common7\Tools\VsDevCmd.bat"
        cmd.exe /d /c "`"$dev`" -no_logo -arch=x64 -host_arch=x64 && set" | ForEach-Object {
            if($_ -match '^([^=]+)=(.*)$'){[Environment]::SetEnvironmentVariable($Matches[1],$Matches[2],'Process')}
        }
    }
}
$out="$root\build-$Config"
cmake -S $root -B $out -G Ninja "-DCMAKE_BUILD_TYPE=$Config"
if($LASTEXITCODE){throw 'Configure failed'}
cmake --build $out --parallel 4
if($LASTEXITCODE){throw 'Build failed'}
