# Game-free: a player's build started from what TriforceSetup unpacks, not from the repository (the twin of
# scripts/linux/check_player_build.sh). CI packs Triforce-Tools.zip but never builds with it, so a file the zip leaves out
# would be found by every player instead.
#
#   scripts/windows/check_player_build.ps1 -Zip <Triforce-Tools.zip>
#
# The zip is unpacked as the launcher does (a tools\ folder). Then nx2\build.py --standalone runs with the tools' own Python and
# llvm-mingw only, in an otherwise bare environment, with the environment the launcher sets (BuildRunner.StartInfo: RX_CPM,
# WGPU_NATIVE, HOOKSHOT_MINGW for the folders that exist) and RX_VK_ONLY=1: the Vulkan back end alone, which needs no lift.
# No game file is read or needed. Without a game it cannot check the lift, the lifted chunks' compile, the link, or a run.
param([Parameter(Mandatory)][string]$Zip)
$ErrorActionPreference = 'Stop'
function Fail($m) { Write-Host "check_player_build: $m"; exit 1 }
if (-not (Test-Path -LiteralPath $Zip -PathType Leaf)) { Fail "no tools zip at $Zip" }
$tmp = Join-Path ([IO.Path]::GetTempPath()) ("triforce-player-" + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $tmp | Out-Null
try {
    Write-Host "== unpack $Zip"
    Expand-Archive -LiteralPath $Zip -DestinationPath $tmp -Force
    $t = Join-Path $tmp 'tools'
    $need = 'python\python.exe', 'nx2\build.py', 'nx2\make_game.py', 'llvm-mingw\bin\clang.exe', 'cpm', 'host', 'gpu', 'version.txt'
    $missing = $need | Where-Object { -not (Test-Path -LiteralPath (Join-Path $t $_)) }
    if ($missing) { Fail "the tools zip lacks: $($missing -join ', ')" }

    # (a bare environment: nothing of the runner's PATH, Python or compilers stands in for what the zip lacks)
    $sys = $env:SystemRoot
    $work = Join-Path $tmp 'work'
    New-Item -ItemType Directory -Path $work, "$tmp\home" | Out-Null
    $e = @{ SystemRoot = $sys; PATH = "$sys\System32;$sys"; TEMP = $tmp; TMP = $tmp; USERPROFILE = "$tmp\home"; HOME = "$tmp\home"
            PYTHONIOENCODING = 'utf-8'; OOT_WORK = $work; RX_RELEASE = '1'; RX_VK_ONLY = '1'
            RX_CPM = "$t\cpm"; HOOKSHOT_MINGW = "$t\llvm-mingw" }
    if (Test-Path "$t\wgpu-native") { $e.WGPU_NATIVE = "$t\wgpu-native" }

    Write-Host "== nx2\build.py --standalone (RX_VK_ONLY=1, no game)"
    $psi = [Diagnostics.ProcessStartInfo]::new("$t\python\python.exe")
    foreach ($a in '-I', '-B', '-u', '-X', 'utf8', 'nx2\build.py', '--standalone', '--jobs', '2') { $psi.ArgumentList.Add($a) }
    $psi.WorkingDirectory = $t
    $psi.UseShellExecute = $false
    $psi.Environment.Clear()
    foreach ($k in $e.Keys) { $psi.Environment[$k] = $e[$k] }
    $p = [Diagnostics.Process]::Start($psi)
    $p.WaitForExit()
    if ($p.ExitCode -ne 0) { Fail "nx2\build.py exited $($p.ExitCode): a player's build fails from this zip (a file or tool it needs is missing, see above)" }
    Write-Host "a player's build starts, and its Vulkan back end compiles, from the tools zip"
} finally {
    Remove-Item -LiteralPath $tmp -Recurse -Force -ErrorAction SilentlyContinue
}
