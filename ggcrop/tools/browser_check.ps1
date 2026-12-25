# Developer check: a headless browser opens the cuts made by the self test and says which frames it shows.
$root = Split-Path $PSScriptRoot
$browser = @("${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe", "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe",
  "$env:ProgramFiles\Google\Chrome\Application\chrome.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $browser) { Write-Host 'no browser found, check skipped'; exit 0 }
$page = 'file:///' + ((Join-Path $root 'test_results\web.html') -replace '\\', '/' -replace ' ', '%20')
$log = Join-Path $root 'test_results\web.log'
$a = @('--headless=new', '--disable-gpu', '--no-first-run', '--mute-audio', '--enable-logging=stderr', "--user-data-dir=`"$root\obj\browser`"", "`"$page`"")
$p = Start-Process $browser -ArgumentList $a -PassThru -NoNewWindow -RedirectStandardError $log -RedirectStandardOutput "$log.out"
try { $p.PriorityClass = 'BelowNormal' } catch {}
for ($i = 0; $i -lt 80; $i++) {
  Start-Sleep -Milliseconds 500
  if ((Get-Content $log -ErrorAction SilentlyContinue) -match 'RESULT done') { break }
}
# only the browser started here, by its process id
& taskkill /T /F /PID $p.Id 2>$null | Out-Null
$r = [regex]::Matches((Get-Content $log -Raw), '"(RESULT [^"]*)"')
if (-not $r.Count) { Write-Host 'BROWSER CHECK GAVE NOTHING' }
foreach ($m in $r) { Write-Host $m.Groups[1].Value }
