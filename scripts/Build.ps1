param([ValidateSet('Debug','Release')][string]$Configuration = 'Release')
. "$PSScriptRoot\Environment.ps1"
if (-not $msbuildExe) { throw 'MSBuild not found. Install Visual Studio with Desktop development with C++.' }
Push-Location -LiteralPath $projectRoot
try {
    & $msbuildExe "$projectRoot\SpatialVisionLab.sln" /m:2 /p:Configuration=$Configuration /p:Platform=x64 /v:minimal /nologo
    if ($LASTEXITCODE -ne 0) { throw 'Build failed.' }
    Write-Host "Build OK: $projectRoot\bin\$Configuration\SpatialVisionLab.exe"
} finally { Pop-Location }
