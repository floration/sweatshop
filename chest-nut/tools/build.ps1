# Folds src/ into one index.html, then checks it in a headless browser (own profile, no window).
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$obj = Join-Path $root 'obj'
New-Item -ItemType Directory -Force $obj | Out-Null
function Read-Text($p) { [IO.File]::ReadAllText((Join-Path $root $p)) }
$js = (Read-Text 'src\font.js') + "`n" + (Read-Text 'src\data.js') + "`n" + (Read-Text 'src\game.js')
$page = (Read-Text 'src\page.html').Replace('/*CSS*/', (Read-Text 'src\style.css'))
$utf8 = New-Object Text.UTF8Encoding $false
[IO.File]::WriteAllText((Join-Path $root 'index.html'), $page.Replace('/*JS*/', $js), $utf8)
[IO.File]::WriteAllText((Join-Path $obj 'test.html'), $page.Replace('/*JS*/', $js + "`n" + (Read-Text 'test\test.js')), $utf8)
Write-Host ('index.html ' + [int]((Get-Item (Join-Path $root 'index.html')).Length / 1024) + ' KB')

$browser = @("$env:ProgramFiles\Google\Chrome\Application\chrome.exe", "${env:ProgramFiles(x86)}\Google\Chrome\Application\chrome.exe",
  "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe", "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe") |
  Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $browser) { Write-Host 'No Chrome or Edge found, skipped the tests.'; Write-Host 'BUILD OK'; exit 0 }

$url = 'file:///' + (Join-Path $obj 'test.html').Replace('\', '/').Replace(' ', '%20')
function Invoke-Page($scene, $size, $ms, $extra) {
  $prof = Join-Path $obj "profile_$scene"
  if (Test-Path $prof) { Remove-Item -Recurse -Force $prof -ErrorAction SilentlyContinue }
  $a = @('--headless=new', '--disable-gpu', '--no-first-run', '--mute-audio', '--hide-scrollbars', '--enable-logging=stderr',
    "--user-data-dir=`"$prof`"", "--window-size=$size", "--virtual-time-budget=$ms") + $extra + "`"$url#$scene`""
  $out = Join-Path $obj "$scene.out"
  $p = Start-Process $browser $a -PassThru -NoNewWindow -RedirectStandardOutput $out -RedirectStandardError "$out.err"
  if (-not $p.WaitForExit(60000)) { $p.Kill(); Write-Host "$scene timed out" }
  Select-String -Path "$out.err" -Pattern 'CONSOLE' -ErrorAction SilentlyContinue | Select-Object -First 5 | ForEach-Object { Write-Host "[$scene] $($_.Line)" }
  Remove-Item -Recurse -Force $prof -ErrorAction SilentlyContinue
}

Invoke-Page 'self' '1280,800' 3000 @('--dump-dom')
$dom = [IO.File]::ReadAllText((Join-Path $obj 'self.out'))
$m = [regex]::Match($dom, 'SELFTEST([\s\S]*?)ENDTEST(?=\s*</pre>)')
if (-not $m.Success) { Write-Host 'Self test did not finish.'; exit 1 }
Write-Host $m.Groups[1].Value
if ($m.Groups[1].Value -match 'FAIL') { exit 1 }

$shots = Join-Path $obj 'shots'
New-Item -ItemType Directory -Force $shots | Out-Null
foreach ($s in @(@('start', '1280,800', 4000), @('many', '1600,900', 5000), @('huge', '1280,800', 5000), @('pop', '1280,800', 4800), @('haul', '1280,800', 8000),
    @('stash', '1280,800', 3000), @('peen', '1280,800', 3000), @('brags', '1280,800', 3000), @('card', '1280,800', 2000),
    @('font', '1280,800', 1500), @('sprites', '1280,800', 1500), @('phone', '500,900', 4000))) {
  Invoke-Page $s[0] $s[1] $s[2] @("--screenshot=`"$(Join-Path $shots ($s[0] + '.png'))`"")
}
Write-Host 'BUILD OK'
