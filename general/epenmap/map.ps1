# Photographs obj\map.html in a headless browser at idle priority: epenstein3d_map.png
$ErrorActionPreference = 'Stop'
$obj = Join-Path $PSScriptRoot 'obj'
$browser = @("$env:ProgramFiles\Google\Chrome\Application\chrome.exe", "${env:ProgramFiles(x86)}\Google\Chrome\Application\chrome.exe",
  "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe", "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $browser) { Write-Host 'No Chrome or Edge found, skipping the Epenstein3D map.'; exit 0 }
$png = Join-Path $PSScriptRoot 'epenstein3d_map.png'
if (Test-Path $png) { Remove-Item $png }
$size = Get-Content "$obj\size.txt"
$page = 'file:///' + ((Join-Path $obj 'map.html') -replace '\\', '/' -replace ' ', '%20')
$a = @('--headless=new', '--disable-gpu', '--no-first-run', '--hide-scrollbars', '--virtual-time-budget=3000',
  "--user-data-dir=`"$obj\profile`"", "--window-size=$size", "--screenshot=`"$png`"", "`"$page`"")
$p = Start-Process $browser -ArgumentList $a -PassThru -NoNewWindow -RedirectStandardOutput "$obj\shot.txt" -RedirectStandardError "$obj\shot.err"
try { $p.PriorityClass = 'Idle'; $p.ProcessorAffinity = 0xFF } catch {}
if (-not $p.WaitForExit(60000)) { & taskkill /T /F /PID $p.Id | Out-Null; throw 'browser hung on the map' }
if (-not (Test-Path $png)) { throw 'no map picture' }
Write-Host 'map picture: epenmap\epenstein3d_map.png'
exit 0
