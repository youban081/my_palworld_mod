param(
    [Parameter(Mandatory=$true)][string]$GameDirectory,
    [string]$Package = '',
    [switch]$Enable
)
$ErrorActionPreference = 'Stop'
if ([string]::IsNullOrWhiteSpace($Package)) {
    $Package = Join-Path $PSScriptRoot '..\dist\palworld_optimizer'
}
if (Get-Process -Name 'Palworld-Win64-Shipping','PalServer-Win64-Shipping' -ErrorAction SilentlyContinue) {
    throw 'Close Palworld and the server before installing.'
}
$gameRoot = (Resolve-Path -LiteralPath $GameDirectory).Path
$ueRoot = Join-Path $gameRoot 'Pal\Binaries\Win64\ue4ss'
$ueDll = Join-Path $ueRoot 'UE4SS.dll'
if (-not (Test-Path -LiteralPath $ueDll -PathType Leaf)) { throw 'Existing UE4SS installation not found. This script does not install UE4SS.' }
$hash = (Get-FileHash -LiteralPath $ueDll -Algorithm SHA256).Hash
if ($hash -ne '2D76EEE05CD3DE480539F1D96DA7366BF8FE445EF6B85A5C9DDD38BD503E508E') {
    throw 'UE4SS differs from pinned ba2efd55 build. Rebuild and validate against your version.'
}
$source = (Resolve-Path -LiteralPath $Package).Path
if (-not (Test-Path -LiteralPath (Join-Path $source 'dlls\main.dll') -PathType Leaf)) { throw 'Package DLL missing.' }
$mods = Join-Path $ueRoot 'Mods'
$target = Join-Path $mods 'palworld_optimizer'
if (Test-Path -LiteralPath $target) { throw 'Target already exists. Rename it for backup before installing.' }
New-Item -ItemType Directory -Path $target -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $source 'dlls') -Destination $target -Recurse
Copy-Item -LiteralPath (Join-Path $source 'config') -Destination $target -Recurse
Set-Content -LiteralPath (Join-Path $target 'optimizer_owned.txt') -Value 'palworld_optimizer_0.1.0'
if ($Enable) { New-Item -ItemType File -Path (Join-Path $target 'enabled.txt') | Out-Null }
Write-Output "Installed: $target (enabled=$Enable). No other mods or UE4SS files changed."
