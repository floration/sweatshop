@echo off
rem Clears old Quark builds and compiler leftovers. Shows what it would delete and asks first.
setlocal
set "SELF=%~f0"
powershell -NoProfile -ExecutionPolicy Bypass -Command "iex ((Get-Content -LiteralPath $env:SELF -Raw) -split ('#P'+'S#'),2)[1]"
if not defined QC_YES pause
exit /b
#PS#
$keep = 10   # how many of the newest builds stay
$builds = if ($env:QC_BUILDS) { $env:QC_BUILDS } else { Join-Path $env:USERPROFILE 'quark-builds' }
$desk = if ($env:QC_DESK) { $env:QC_DESK } else { Join-Path $env:USERPROFILE 'Desktop\Quark' }

function Test-Link($d) { [bool]($d.Attributes -band [IO.FileAttributes]::ReparsePoint) }
function Get-Size($item) {   # bytes, never through links
  if (-not $item.PSIsContainer) { return $item.Length }
  $sum = 0L; $todo = New-Object System.Collections.Stack; $todo.Push($item)
  while ($todo.Count) {
    foreach ($c in @(Get-ChildItem -LiteralPath $todo.Pop().FullName -Force -ErrorAction SilentlyContinue)) {
      if (Test-Link $c) { continue }
      if ($c.PSIsContainer) { $todo.Push($c) } else { $sum += $c.Length }
    }
  }
  $sum
}
function Find-BuildWin($dir, $depth) {   # real CMake output folders only
  foreach ($c in @(Get-ChildItem -LiteralPath $dir -Directory -Force -ErrorAction SilentlyContinue)) {
    if (Test-Link $c) { continue }
    if ($c.Name -eq 'build-win') { if (Test-Path -LiteralPath (Join-Path $c.FullName 'CMakeCache.txt')) { $c } }
    elseif ($depth -gt 1 -and $c.Name -ne '.git') { Find-BuildWin $c.FullName ($depth - 1) }
  }
}
function Clear-Items($title, $items) {
  $items = @($items)
  Write-Host ''
  Write-Host $title -ForegroundColor Yellow
  if (-not $items.Count) { Write-Host '  Nothing to delete.'; return }
  $total = 0L
  foreach ($i in $items) { $s = Get-Size $i; $total += $s; Write-Host ('  {0,7:N0} MB  {1}' -f ($s / 1MB), $i.FullName) }
  Write-Host ('  {0} items, {1:N1} GB' -f $items.Count, ($total / 1GB))
  $a = if ($env:QC_YES) { 'y' } else { Read-Host 'Delete these for good? (y/n)' }
  if ($a -notmatch '^\s*y(es)?\s*$') { Write-Host '  Left alone.'; return }
  $running = @(Get-Process -ErrorAction SilentlyContinue | ForEach-Object { try { $_.Path } catch {} } | Where-Object { $_ })
  foreach ($i in $items) {
    $in = $i.FullName + '\'
    if (@($running | Where-Object { $_.StartsWith($in, 'OrdinalIgnoreCase') }).Count) { Write-Host "  In use, skipped: $($i.Name)"; continue }
    if ($i.PSIsContainer) { & cmd /c rd /s /q "$($i.FullName)" } else { Remove-Item -LiteralPath $i.FullName -Force -ErrorAction Continue }
    if (Test-Path -LiteralPath $i.FullName) { Write-Host "  Could not fully delete: $($i.FullName)" -ForegroundColor Red }
  }
  Write-Host '  Done.'
}

if (Get-Process cmake, mingw32-make, cc1plus -ErrorAction SilentlyContinue) {
  Write-Host 'Something is compiling right now. Run this again when it is finished.' -ForegroundColor Red
  return
}

if (Test-Path -LiteralPath $builds) {
  $name = '^(quark-\d+\.\d+\.\d+.*|ci-.+-(windows|linux|macos))$'
  $all = @(Get-ChildItem -LiteralPath $builds -Directory -Force | Where-Object { $_.Name -match $name -and -not (Test-Link $_) } | Sort-Object LastWriteTime -Descending)
  $old = @($all | Select-Object -Skip $keep | Where-Object { $_.Name -notmatch '-dirty$' })
  # A zip goes when its unpacked folder is there too: it is the same build twice.
  $zips = @(Get-ChildItem -LiteralPath $builds -File -Force | Where-Object { $_.Extension -eq '.zip' -and $_.BaseName -match $name -and ($all.Name -contains $_.BaseName) })
  Clear-Items "1. OLD BUILDS. Keeps 'latest', the newest $keep, and every -dirty build (those can't be rebuilt)." $old
  Clear-Items '2. ZIPS of builds that also have (or just had) a normal folder.' $zips
} else { Write-Host "No folder $builds" }

if (Test-Path -LiteralPath $desk) {
  # repository\build-win holds the helper program the Quarkology editors run.
  $spare = (Join-Path $desk 'repository') + '\'
  $bw = @(Find-BuildWin $desk 5 | Where-Object { -not $_.FullName.StartsWith($spare, 'OrdinalIgnoreCase') })
  Clear-Items '3. COMPILER LEFTOVERS (build-win). No source code in these. The next build in each copy is slow once.' $bw
} else { Write-Host "No folder $desk" }

Write-Host ''
Write-Host ('Free on C: now: {0:N1} GB' -f ((Get-PSDrive C).Free / 1GB)) -ForegroundColor Green
