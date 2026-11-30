$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$fixture = Join-Path $root ('artifacts\install_test_' + [Guid]::NewGuid().ToString('N'))
$ue = Join-Path $fixture 'Pal\Binaries\Win64\ue4ss'
$mods = Join-Path $ue 'Mods'
$target = Join-Path $mods 'palworld_optimizer'
$install = Join-Path $root 'scripts\install.ps1'
$uninstall = Join-Path $root 'scripts\uninstall.ps1'
$package = Join-Path $root 'dist\palworld_optimizer'
$script:checks = 0
function Check([bool]$condition, [string]$message) {
    $script:checks++
    if (-not $condition) { throw $message }
}
function Must-Reject([scriptblock]$action, [string]$message) {
    $rejected = $false
    try { & $action | Out-Null } catch { $rejected = $true }
    Check $rejected $message
}
New-Item -ItemType Directory -Path $ue -Force | Out-Null
Set-Content -LiteralPath (Join-Path $ue 'UE4SS.dll') -Value 'wrong_version'
Must-Reject { & $install -GameDirectory $fixture -Package $package } 'Wrong UE4SS hash must be rejected'
Check (-not (Test-Path -LiteralPath $target)) 'Wrong hash must not create target'
Copy-Item -LiteralPath (Join-Path $root 'third_party\ue4ss\ue4ss\UE4SS.dll') -Destination (Join-Path $ue 'UE4SS.dll') -Force
& $install -GameDirectory $fixture | Out-Null
Check ((Test-Path -LiteralPath (Join-Path $target 'dlls\main.dll')) -and (-not (Test-Path -LiteralPath (Join-Path $target 'enabled.txt')))) 'Default install must remain disabled'
$before = (Get-FileHash -LiteralPath (Join-Path $target 'config\optimizer.toml')).Hash
Must-Reject { & $install -GameDirectory $fixture -Package $package -Enable } 'Existing installation must not be overwritten'
Check ((Get-FileHash -LiteralPath (Join-Path $target 'config\optimizer.toml')).Hash -eq $before) 'Rejected reinstall must preserve config'
& $uninstall -GameDirectory $fixture | Out-Null
Check (-not (Test-Path -LiteralPath $target)) 'Uninstall must move target'
$backup = Get-ChildItem -LiteralPath $mods -Directory | Where-Object Name -Like 'palworld_optimizer_backup_*'
Check (($backup.Count -eq 1) -and (Test-Path -LiteralPath (Join-Path $backup[0].FullName 'config\optimizer.toml'))) 'Backup must retain config'
& $install -GameDirectory $fixture -Package $package -Enable | Out-Null
Check (Test-Path -LiteralPath (Join-Path $target 'enabled.txt')) 'Enable switch must activate mod'
# Only remove our single test-created marker, never a user's installation.
Remove-Item -LiteralPath (Join-Path $target 'optimizer_owned.txt')
Must-Reject { & $uninstall -GameDirectory $fixture } 'Uninstall without ownership marker must be rejected'
Check (Test-Path -LiteralPath (Join-Path $target 'enabled.txt')) 'Rejected uninstall must preserve enabled marker'
Write-Output "$script:checks installation checks passed. Fixture: $fixture"
