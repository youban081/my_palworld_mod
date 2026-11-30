param([string]$BuildDirectory = (Join-Path $PSScriptRoot '..\build'))
$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$dll = Join-Path $BuildDirectory 'mod\palworld_optimizer\dlls\main.dll'
if (-not (Test-Path -LiteralPath $dll -PathType Leaf)) { throw 'Build Release first.' }
$destination = Join-Path $root 'dist\palworld_optimizer'
New-Item -ItemType Directory -Path (Join-Path $destination 'dlls') -Force | Out-Null
Copy-Item -LiteralPath $dll -Destination (Join-Path $destination 'dlls\main.dll') -Force
Copy-Item -LiteralPath (Join-Path $root 'config') -Destination $destination -Recurse -Force
Set-Content -LiteralPath (Join-Path $destination 'optimizer_owned.txt') -Value 'palworld_optimizer_0.1.0'
# Deliberately disabled in distribution; install.ps1 -Enable activates it.
Write-Output "Package: $destination"
