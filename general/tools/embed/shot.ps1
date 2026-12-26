# Takes one picture of the embed preview page in a headless browser at idle priority.
$ErrorActionPreference = 'Stop'
$obj = Join-Path $PSScriptRoot 'obj'
$html = Join-Path $obj 'preview.html'
if (-not (Test-Path $html)) { exit 0 }
$browser = @("$env:ProgramFiles\Google\Chrome\Application\chrome.exe", "${env:ProgramFiles(x86)}\Google\Chrome\Application\chrome.exe",
  "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe", "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $browser) { Write-Host 'No Chrome or Edge found, skipping the embed picture.'; exit 0 }
$png = Join-Path $obj 'preview.png'
if (Test-Path $png) { Remove-Item $png }
$page = 'file:///' + ($html -replace '\\', '/' -replace ' ', '%20')
$a = @('--headless=new', '--disable-gpu', '--no-first-run', '--hide-scrollbars', '--force-device-scale-factor=2',
  "--user-data-dir=`"$obj\profile`"", '--window-size=580,520', "--screenshot=`"$png`"", "`"$page`"")
$p = Start-Process $browser -ArgumentList $a -PassThru -NoNewWindow -RedirectStandardOutput "$obj\shot.txt" -RedirectStandardError "$obj\shot.err"
try { $p.PriorityClass = 'Idle'; $p.ProcessorAffinity = 0xFF } catch {}
if (-not $p.WaitForExit(60000)) { & taskkill /T /F /PID $p.Id | Out-Null; throw 'browser hung on the embed preview' }
if (-not (Test-Path $png)) { throw 'no embed picture' }
Write-Host 'embed picture: tools\embed\obj\preview.png'
exit 0
