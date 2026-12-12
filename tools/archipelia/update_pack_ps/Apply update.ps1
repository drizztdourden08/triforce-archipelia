# Applies the update pack beside this script (files\ and manifest.txt) to a Triforce game folder. PowerShell 5.1.
# Nothing is deleted from the game folder. Every file about to be replaced is first copied to _previous\<stamp>\files\.
param([string]$GameFolder, [switch]$DryRun)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'update-common.ps1')
try {
    if (-not $GameFolder) { $GameFolder = $env:KP_GAME }
    if (-not $GameFolder) { $GameFolder = Read-Host 'Game folder (the one that has Triforce.exe)' }
    $game = [IO.Path]::GetFullPath($GameFolder.Trim().Trim('"')).TrimEnd('\')
    if (-not [IO.File]::Exists((Get-LongPath (Join-Path $game 'Triforce.exe')))) { throw "'$game' has no Triforce.exe: not a Triforce game folder." }

    $pack = Join-Path $PSScriptRoot 'files'
    $rels = @(Get-RelFiles $pack)
    if ($rels.Count -eq 0) { throw "This pack has no files in '$pack'." }
    $replaced = @(); $added = @(); $newBytes = 0; $backBytes = 0
    foreach ($r in $rels) {
        if (-not (Test-SafeRelPath $r)) { throw "Unsafe path in the pack: $r" }
        $len = Get-FileLength (Join-Path $pack $r); $newBytes += $len
        if ([IO.File]::Exists((Get-LongPath (Join-Path $game $r)))) { $replaced += $r; $backBytes += Get-FileLength (Join-Path $game $r) } else { $added += $r }
    }
    $free = Get-FreeBytes $game
    Write-Host ("Game folder: $game")
    Write-Host ("To replace: {0} files, to add: {1} files, new data {2}, backup {3}, free space {4}" -f $replaced.Count, $added.Count, (Format-Size $newBytes), (Format-Size $backBytes), $(if ($free -ge 0) { Format-Size $free } else { 'unknown' }))
    if ($DryRun) { Write-Host 'Dry run: nothing was changed.'; exit 0 }

    Assert-GameClosed $game
    $need = $newBytes + $backBytes + 256MB
    if ($free -ge 0 -and $free -lt $need) { throw ("Not enough free space: need about {0}, have {1}." -f (Format-Size $need), (Format-Size $free)) }

    $stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
    $prev = Join-Path $game '_previous'
    $stampDir = Join-Path $prev $stamp
    $backup = Join-Path $stampDir 'files'
    Write-Host "Backing up $($replaced.Count) files to $backup ..."
    foreach ($r in $replaced) { Copy-One (Join-Path $game $r) (Join-Path $backup $r) }
    $record = @("# Update ${stamp}: replaced files have a copy under files\; added files did not exist before.")
    $record += $replaced | ForEach-Object { "replaced`t$_" }
    $record += $added | ForEach-Object { "added`t$_" }
    Write-TextFile (Join-Path $stampDir 'record.txt') $record
    foreach ($r in $replaced) {
        if ((Get-FileLength (Join-Path $backup $r)) -ne (Get-FileLength (Join-Path $game $r))) { throw "Backup of $r is incomplete. Nothing was changed." }
    }
    Write-Host 'Backup is complete.'

    # The go-back pair goes in before any file changes, so it is there if the copy below stops midway.
    Copy-One (Join-Path $PSScriptRoot 'go-back.ps1') (Join-Path $prev 'go-back.ps1')
    Copy-One (Join-Path $PSScriptRoot 'update-common.ps1') (Join-Path $prev 'update-common.ps1')
    Copy-One (Join-Path $PSScriptRoot 'Go back to previous version.cmd') (Join-Path $game 'Go back to previous version.cmd')

    $n = 0
    try {
        foreach ($r in $rels) {
            Copy-One (Join-Path $pack $r) (Join-Path $game $r)
            $n++; if ($n % 200 -eq 0) { Write-Host "  $n of $($rels.Count) copied" }
        }
    } catch {
        Write-Host "COPY FAILED after $n of $($rels.Count) files: $($_.Exception.Message)" -ForegroundColor Red
        Write-Host "The game folder is half updated. Run 'Go back to previous version.cmd' in it: that restores every replaced file and removes the added ones." -ForegroundColor Red
        exit 1
    }
    Write-TextFile (Join-Path $stampDir 'applied.txt') @("applied $(Get-Date -Format s)")
    Write-Host "Done: $($replaced.Count) replaced, $($added.Count) added. 'Go back to previous version.cmd' is in the game folder."
    exit 0
} catch {
    Write-Host "Stopped: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
