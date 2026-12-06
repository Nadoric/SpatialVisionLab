$ErrorActionPreference = 'Stop'
$projectRoot = [System.IO.Path]::GetFullPath("$PSScriptRoot\..")
$cmakeExe = (Get-Command cmake.exe -ErrorAction SilentlyContinue).Source
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$msbuildExe = (Get-Command MSBuild.exe -ErrorAction SilentlyContinue).Source
if (-not $msbuildExe -and (Test-Path -LiteralPath $vswhere)) {
    $msbuildExe = & $vswhere -latest -products '*' -requires Microsoft.Component.MSBuild -find 'MSBuild\Current\Bin\MSBuild.exe' | Select-Object -First 1
}
$sdkRoot = Join-Path $projectRoot 'third_party'
$qtRoot = Join-Path $sdkRoot 'qt'
$pclRoot = Join-Path $sdkRoot 'pcl'
$opencvRoot = Join-Path $sdkRoot 'opencv'
# 仅修改当前脚本进程及其子进程的 PATH，不改系统环境变量。
$env:PATH = "$pclRoot\bin;$pclRoot\3rdParty\VTK\bin;$pclRoot\3rdParty\FLANN\bin;$pclRoot\3rdParty\Qhull\bin;$sdkRoot\openni2\Redist;$qtRoot\bin;$env:PATH"
$env:QT_QPA_PLATFORM_PLUGIN_PATH = "$qtRoot\plugins\platforms"
$env:PATH = "$opencvRoot\build\x64\vc16\bin;$env:PATH"
