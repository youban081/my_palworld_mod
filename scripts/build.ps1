param([switch]$Asan)
$ErrorActionPreference = 'Stop'
$cmake = Get-Command cmake -ErrorAction SilentlyContinue
if ($cmake) { $cmakeExe = $cmake.Source }
else {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
    $installation = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $cmakeExe = Join-Path $installation 'Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe'
}
Push-Location (Join-Path $PSScriptRoot '..')
try {
    $preset = if ($Asan) { 'asan' } else { 'vs_release' }
    $buildPreset = if ($Asan) { 'asan' } else { 'release' }
    & $cmakeExe --preset $preset
    if ($LASTEXITCODE) { throw 'Configure failed' }
    & $cmakeExe --build --preset $buildPreset
    if ($LASTEXITCODE) { throw 'Build failed' }
    & (Join-Path (Split-Path $cmakeExe) 'ctest.exe') --preset $buildPreset
    if ($LASTEXITCODE) { throw 'Tests failed' }
} finally { Pop-Location }
