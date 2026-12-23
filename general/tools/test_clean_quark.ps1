# Runs clean_quark.bat on made-up folders inside cdexplorer\obj and checks what is left. Never touches the real ones.
$ErrorActionPreference = 'Stop'
$t = Join-Path (Split-Path $PSScriptRoot) 'cdexplorer\obj\cleantest'
if (Test-Path $t) { & cmd /c rd /s /q "$t" }
$b = "$t\quark builds"; $d = "$t\Quark"
function New-File($p) { New-Item -ItemType Directory -Force (Split-Path $p) | Out-Null; Set-Content -LiteralPath $p 'x' }
1..14 | ForEach-Object {
  $n = "quark-1.19.$_-abc$_"; New-File "$b\$n\quark.exe"; New-File "$b\$n.zip"
  (Get-Item "$b\$n").LastWriteTime = (Get-Date).AddDays($_ - 20)
}
New-File "$b\quark-1.17.0-old-dirty\quark.exe"; (Get-Item "$b\quark-1.17.0-old-dirty").LastWriteTime = (Get-Date).AddDays(-60)
New-File "$b\latest\quark.exe"; New-File "$b\production\quark.exe"; New-File "$b\notes.zip"; New-File "$b\quark-1.16.0-only.zip"
foreach ($c in 'wt-a', 'repository', 'working-repo\.claude\worktrees\w') { New-File "$d\$c\build-win\CMakeCache.txt"; New-File "$d\$c\src\main.cpp" }
New-File "$d\wt-b\build-win\mine.txt"
New-File "$t\outside\precious.txt"
& cmd /c mklink /J "$d\wt-a\build-win\link" "$t\outside" | Out-Null
& cmd /c mklink /J "$d\linked" "$t\outside" | Out-Null

$env:QC_BUILDS = $b; $env:QC_DESK = $d; $env:QC_YES = '1'
& cmd /c "`"$PSScriptRoot\clean_quark.bat`"" | Out-File "$t\out.txt"

$bad = @()
function Assert($ok, $what) { if (-not $ok) { $script:bad += $what } }
1..4 | ForEach-Object { Assert (-not (Test-Path "$b\quark-1.19.$_-abc$_")) "old build $_ stayed" }
5..14 | ForEach-Object { Assert (Test-Path "$b\quark-1.19.$_-abc$_\quark.exe") "new build $_ went" }
1..14 | ForEach-Object { Assert (-not (Test-Path "$b\quark-1.19.$_-abc$_.zip")) "zip $_ stayed" }
foreach ($p in "$b\quark-1.17.0-old-dirty\quark.exe", "$b\latest\quark.exe", "$b\production\quark.exe", "$b\notes.zip", "$b\quark-1.16.0-only.zip",
  "$d\wt-a\src\main.cpp", "$d\repository\build-win\CMakeCache.txt", "$d\working-repo\.claude\worktrees\w\src\main.cpp", "$d\wt-b\build-win\mine.txt", "$t\outside\precious.txt") { Assert (Test-Path $p) "lost $p" }
foreach ($p in "$d\wt-a\build-win", "$d\working-repo\.claude\worktrees\w\build-win") { Assert (-not (Test-Path $p)) "stayed $p" }
if ($bad) { Get-Content "$t\out.txt"; Write-Host "clean_quark test: FAIL $($bad -join '; ')"; exit 1 }
Get-Content "$t\out.txt"
& cmd /c rd /s /q "$t"
Write-Host 'clean_quark test: PASS'
exit 0
