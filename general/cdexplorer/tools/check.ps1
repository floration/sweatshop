# Opens cdexplorer\index.html in a headless browser, one at a time and at idle priority:
# runs the page's own self test, then takes pictures of a few places on the map.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$obj = Join-Path $root 'obj'
$browser = @("$env:ProgramFiles\Google\Chrome\Application\chrome.exe", "${env:ProgramFiles(x86)}\Google\Chrome\Application\chrome.exe",
  "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe", "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $browser) { Write-Host 'No Chrome or Edge found, skipping the browser test.'; exit 0 }
$page = 'file:///' + ((Join-Path $root 'index.html') -replace '\\', '/' -replace ' ', '%20')
$profileDir = Join-Path $obj 'profile'

function Invoke-Page($hash, $size, $extra, $out) {
  $a = @('--headless=new', '--disable-gpu', '--no-first-run', '--mute-audio', '--hide-scrollbars', '--enable-logging=stderr', "--user-data-dir=`"$profileDir`"", "--window-size=$size", '--virtual-time-budget=9000') + $extra + "`"$page#$hash`""
  $p = Start-Process $browser -ArgumentList $a -PassThru -NoNewWindow -RedirectStandardOutput $out -RedirectStandardError "$out.err"
  try { $p.PriorityClass = 'Idle'; $p.ProcessorAffinity = 0xFF } catch {}
  if (-not $p.WaitForExit(120000)) { & taskkill /T /F /PID $p.Id | Out-Null; throw "browser hung on $hash" }
  $e = (Get-Content "$out.err" -ErrorAction SilentlyContinue) -match 'CONSOLE.*(Error|broke)'
  if ($e) { throw "page error on ${hash}: $($e[0])" }
}

$sw = [Diagnostics.Stopwatch]::StartNew()
Invoke-Page 'selftest' '1600,1000' @('--dump-dom') "$obj\test.html"
Write-Host "self test took $([math]::Round($sw.Elapsed.TotalSeconds, 1)) s"
$t = [regex]::Match((Get-Content "$obj\test.html" -Raw), '(?s)<pre id="selftest">(.*?)</pre>').Groups[1].Value
Write-Host "self test: $t"
if ($t -notlike 'PASS*') { exit 1 }

$shots = @(
  @('home', '1600,1000', 'shot=home'),
  @('origin', '1600,1000', 'shot=home&org=1'),
  @('origin2', '1600,1000', 'shot=shared&org=1'),
  @('module', '1600,1000', 'shot=game'),
  @('group', '1600,1000', 'shot=m_combat'),
  @('file', '1600,1000', 'shot=gameshared/gs_pmove&sel=1'),
  @('func', '1600,1000', 'shot=game/g_combat.cpp:G_Damage&sel=1'),
  @('picked', '1600,1000', 'shot=home&hov=server'),
  @('code', '1600,1000', 'shot=game/g_combat.cpp:G_Damage&z=2'),
  @('tour', '1600,1000', 'shot=x&tour=2&at=4'),
  @('search', '1600,1000', 'shot=home&q=bomb'),
  @('phone', '520,900', 'shot=client/cl_main&sel=1'),
  @('notes', '1600,1000', 'shot=home&notes=1'),
  @('notes_group', '1600,1000', 'shot=m_combat&notes=1'),
  @('notes_file', '1600,1000', 'shot=gameshared/gs_pmove&sel=1&notes=1'),
  @('notes_func', '1600,1000', 'shot=game/g_combat.cpp:G_Damage&sel=1&notes=1'),
  @('notes_bad', '1600,1000', 'shot=a_loadout&notes=1&only=3'),
  @('list', '1600,1000', 'shot=game&sel=1&list=3'),
  @('list_pick', '1600,1000', 'shot=game&sel=1&list=3&pick=1'),
  @('list_phone', '520,900', 'shot=game&sel=1&list=3'),
  @('notes_phone', '520,900', 'shot=client/cl_main&sel=1&notes=1')
)
foreach ($s in $shots) {
  $png = "$obj\$($s[0]).png"
  if (Test-Path $png) { Remove-Item $png }
  Invoke-Page $s[2] $s[1] @("--screenshot=`"$png`"") "$obj\shot.txt"
  if (-not (Test-Path $png)) { throw "no picture for $($s[0])" }
}
Write-Host "pictures: $($shots.Count)"
exit 0
