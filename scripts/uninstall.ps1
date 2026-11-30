param([Parameter(Mandatory=$true)][string]$GameDirectory)
$ErrorActionPreference = 'Stop'
if (Get-Process -Name 'Palworld-Win64-Shipping','PalServer-Win64-Shipping' -ErrorAction SilentlyContinue) { throw 'Close Palworld first.' }
$gameRoot = (Resolve-Path -LiteralPath $GameDirectory).Path
$mods = [IO.Path]::GetFullPath((Join-Path $gameRoot 'Pal\Binaries\Win64\ue4ss\Mods'))
$target = [IO.Path]::GetFullPath((Join-Path $mods 'palworld_optimizer'))
if (-not $target.StartsWith($mods + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) { throw 'Invalid target.' }
if (-not (Test-Path -LiteralPath (Join-Path $target 'optimizer_owned.txt') -PathType Leaf)) { throw 'Ownership marker missing. No changes made.' }
if (Test-Path -LiteralPath (Join-Path $target 'enabled.txt')) { Remove-Item -LiteralPath (Join-Path $target 'enabled.txt') }
$backup = Join-Path $mods ('palworld_optimizer_backup_' + (Get-Date -Format 'yyyyMMdd_HHmmss_fff'))
# Reversible uninstall: verified sibling destination; retain configuration/logs.
if ([IO.Path]::GetDirectoryName([IO.Path]::GetFullPath($backup)) -ne $mods) { throw 'Invalid backup path.' }
Move-Item -LiteralPath $target -Destination $backup
Write-Output "Disabled and moved to $backup. Existing mods and UE4SS remain intact."
