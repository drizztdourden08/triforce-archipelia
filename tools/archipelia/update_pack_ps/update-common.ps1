# Shared helpers of Apply update.ps1 and go-back.ps1. PowerShell 5.1; plain .NET calls so paths with spaces, UNC paths
# (\\pc\share\...) and long paths work. Nothing here needs Python.

function Get-LongPath([string]$p) {
    $p = [IO.Path]::GetFullPath($p)
    if ($p.StartsWith('\\?\')) { return $p }
    if ($p.StartsWith('\\')) { return '\\?\UNC\' + $p.Substring(2) }
    return '\\?\' + $p
}

function Test-FileInUse([string]$path) {
    # Open for exclusive write: fails while any process, on this PC or another one over a share, has the file open.
    $p = Get-LongPath $path
    if (-not [IO.File]::Exists($p)) { return $false }
    try { $s = [IO.File]::Open($p, 'Open', 'ReadWrite', 'None'); $s.Close(); return $false } catch { return $true }
}

function Assert-GameClosed([string]$game) {
    foreach ($n in 'Triforce.exe', 'triforce_vk.dll') {
        if (Test-FileInUse (Join-Path $game $n)) {
            throw "$n in '$game' is in use (the game is running here or on another PC). Close it and run this again."
        }
    }
}

function Test-SafeRelPath([string]$rel) {
    # A record path must stay inside the game folder: no drive, no leading slash, no '..'.
    if ([string]::IsNullOrWhiteSpace($rel) -or [IO.Path]::IsPathRooted($rel) -or $rel.Contains(':')) { return $false }
    if ($rel.StartsWith('\') -or $rel.StartsWith('/')) { return $false }
    foreach ($seg in $rel -split '[\\/]') { if ($seg -eq '..') { return $false } }
    return $true
}

function Get-RelFiles([string]$root) {
    $r = (Get-LongPath $root).TrimEnd('\')
    if (-not [IO.Directory]::Exists($r)) { return @() }
    return @([IO.Directory]::GetFiles($r, '*', 'AllDirectories') | ForEach-Object { $_.Substring($r.Length + 1) })
}

function Copy-One([string]$src, [string]$dst) {
    $d = Get-LongPath $dst
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($d))
    if ([IO.File]::Exists($d)) { [IO.File]::SetAttributes($d, 'Normal') }
    [IO.File]::Copy((Get-LongPath $src), $d, $true)
}

function Get-FileLength([string]$path) { return ([IO.FileInfo](Get-LongPath $path)).Length }

function Get-FreeBytes([string]$path) {
    # -1 when unknown. GetDiskFreeSpaceEx takes a UNC share too (with a trailing backslash).
    if (-not ('KpDisk' -as [type])) {
        Add-Type -TypeDefinition @'
using System.Runtime.InteropServices;
public static class KpDisk {
    [DllImport("kernel32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
    static extern bool GetDiskFreeSpaceEx(string dir, out ulong avail, out ulong total, out ulong free);
    public static long Free(string dir) { ulong a, t, f; return GetDiskFreeSpaceEx(dir, out a, out t, out f) ? (long)a : -1; }
}
'@
    }
    $p = [IO.Path]::GetFullPath($path)
    if (-not $p.EndsWith('\')) { $p += '\' }
    return [KpDisk]::Free($p)
}

function Format-Size([long]$n) {
    if ($n -ge 1GB) { return ('{0:N2} GB' -f ($n / 1GB)) }
    return ('{0:N1} MB' -f ($n / 1MB))
}

function Write-TextFile([string]$path, [string[]]$lines) {
    [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName((Get-LongPath $path)))
    [IO.File]::WriteAllText((Get-LongPath $path), (($lines -join "`r`n") + "`r`n"), (New-Object Text.UTF8Encoding($false)))
}
