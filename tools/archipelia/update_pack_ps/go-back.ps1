# Puts a game folder back to before the newest update (_previous\<stamp>) that was not yet undone. PowerShell 5.1.
# Touches only the files that stamp's record.txt lists; a record path that is absolute or has '..' stops everything.
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'update-common.ps1')
try {
    $game = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..')).TrimEnd('\')
    if (-not [IO.File]::Exists((Get-LongPath (Join-Path $game 'Triforce.exe')))) { throw "'$game' has no Triforce.exe." }
    Assert-GameClosed $game

    $prev = Join-Path $game '_previous'
    $stamps = @([IO.Directory]::GetDirectories((Get-LongPath $prev)) | ForEach-Object { [IO.Path]::GetFileName($_) } | Sort-Object -Descending)
    $pick = $null
    foreach ($s in $stamps) {
        $dir = Join-Path $prev $s
        if ([IO.File]::Exists((Get-LongPath (Join-Path $dir 'undone.txt')))) { continue }
        if (-not [IO.File]::Exists((Get-LongPath (Join-Path $dir 'record.txt')))) { Write-Host "Skipping $s : it has no record (it changed nothing)."; continue }
        $pick = $s; break
    }
    if (-not $pick) { Write-Host 'There is no earlier version left to go back to.'; exit 0 }

    $dir = Join-Path $prev $pick
    $text = [IO.File]::ReadAllText((Get-LongPath (Join-Path $dir 'record.txt')), [Text.Encoding]::UTF8)
    $replaced = @(); $added = @()
    foreach ($line in $text -split "`r?`n") {
        if ($line -eq '' -or $line.StartsWith('#')) { continue }
        $kind, $rel = $line -split "`t", 2
        if (-not (Test-SafeRelPath $rel)) { throw "Unsafe path in the record: $rel. Nothing was changed." }
        if ($kind -eq 'replaced') { $replaced += $rel } elseif ($kind -eq 'added') { $added += $rel } else { throw "Unknown record line: $line" }
    }
    foreach ($r in $replaced) {
        if (-not [IO.File]::Exists((Get-LongPath (Join-Path $dir (Join-Path 'files' $r))))) { throw "Backup of $r is missing in $dir. Nothing was changed." }
    }
    Write-Host "Going back the update of $pick : restoring $($replaced.Count) files, removing $($added.Count) added files ..."
    foreach ($r in $replaced) { Copy-One (Join-Path $dir (Join-Path 'files' $r)) (Join-Path $game $r) }
    $gone = 0
    foreach ($r in $added) {
        $p = Get-LongPath (Join-Path $game $r)
        if ([IO.File]::Exists($p)) { [IO.File]::SetAttributes($p, 'Normal'); [IO.File]::Delete($p); $gone++ }
    }
    Write-TextFile (Join-Path $dir 'undone.txt') @("undone $(Get-Date -Format s)")
    Write-Host "Done: $($replaced.Count) files restored, $gone added files removed. Update $pick is marked undone."
    exit 0
} catch {
    Write-Host "Stopped: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
