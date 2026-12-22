# Folds src/ into one index.html, then checks it in a headless browser (own profile, no window).
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$obj = Join-Path $root 'obj'
$shots = Join-Path $obj 'shots'
New-Item -ItemType Directory -Force $shots | Out-Null
function Read-Text($p) { [IO.File]::ReadAllText((Join-Path $root $p)) }

# Only colors from tools\palette.txt are allowed in the game.
$palette = [regex]::Matches((Read-Text 'tools\palette.txt'), '#[0-9a-f]{6}') | ForEach-Object { $_.Value }
$bad = 0
foreach ($f in 'style.css', 'page.html', 'dev.js', 'data.js', 'gear.js', 'game.js') {
  $n = 0
  foreach ($l in (Read-Text "src\$f") -split "`n") {
    $n++
    foreach ($m in [regex]::Matches($l, '(?<!&)#[0-9a-fA-F]{3,8}\b|\b(rgba?|hsla?|color-mix)\(')) {
      if ($palette -cnotcontains $m.Value) { Write-Host "OFF PALETTE src\$f line ${n}: $($m.Value)"; $bad++ }
    }
  }
}
if ($bad) { exit 1 }

# The font in use goes into the page. "build.bat fonts" adds every .ttf / .otf in uploads\, loose or
# inside a zip, to the dev panel's list.
$every = $args -contains 'fonts'
$use = [regex]::Match((Read-Text 'src\dev.js'), "DEFAULT_FONT = '([^']+)'").Groups[1].Value
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
$notes = Join-Path $obj 'fontinfo'
New-Item -ItemType Directory -Force $notes | Out-Null
$fonts = New-Object Collections.ArrayList
$seen = @{}
function Get-Bytes($stream) { $m = New-Object IO.MemoryStream; $stream.CopyTo($m); $stream.Dispose(); , $m.ToArray() }
function Add-FontFile($name, $from, [byte[]]$bytes) {
  $key = [IO.Path]::GetFileNameWithoutExtension($name).ToLower()
  if ($seen[$key] -or -not ($every -or $name -eq $use)) { return }
  $seen[$key] = $true
  $m = New-Object IO.MemoryStream
  $z = New-Object IO.Compression.GZipStream($m, [IO.Compression.CompressionMode]::Compress)
  $z.Write($bytes, 0, $bytes.Length); $z.Dispose()
  $b = [Convert]::ToBase64String($m.ToArray())
  [void]$fonts.Add('[' + (ConvertTo-Json $name) + ',' + (ConvertTo-Json $from) + ',"' + $b + '"]')
  Write-Host ("font {0,-34} {1,-24} {2,5} KB" -f $name, $from, [int]($b.Length / 1024))
}
foreach ($f in Get-ChildItem (Join-Path $root 'uploads') -File | Sort-Object @{ Expression = { $_.LastWriteTime.ToString('yyyyMMddHHmm') }; Descending = $true }, Name) {   # newest paste on top
  if ($f.Extension -match '^\.(ttf|otf)$') { Add-FontFile $f.Name $f.Name ([IO.File]::ReadAllBytes($f.FullName)) }
  if ($f.Extension -ne '.zip') { continue }
  $zip = [IO.Compression.ZipFile]::OpenRead($f.FullName)
  $n = 0
  foreach ($e in $zip.Entries | Sort-Object Name) {
    if ($e.FullName -match '__MACOSX' -or -not $e.Name) { continue }
    if ($e.Name -match '\.(ttf|otf)$') { Add-FontFile $e.Name $f.Name (Get-Bytes $e.Open()) }
    elseif ($e.Name -match '\.(txt|htm|html|rtf|md)$' -and $e.Length -lt 200000) { $n++; [IO.File]::WriteAllBytes((Join-Path $notes "$($f.BaseName)_$n.txt"), (Get-Bytes $e.Open())) }
  }
  $zip.Dispose()
}
if (-not $seen[[IO.Path]::GetFileNameWithoutExtension($use).ToLower()]) { Write-Host "$use is not in uploads"; exit 1 }
$js = (@('dev', 'data', 'gear', 'game') | ForEach-Object { Read-Text "src\$_.js" }) -join "`n"
$js = $js.Replace('/*FONTS*/[]', "[`n" + ($fonts -join ",`n") + "`n]")
$page = (Read-Text 'src\page.html').Replace('/*CSS*/', (Read-Text 'src\style.css'))
$utf8 = New-Object Text.UTF8Encoding $false
[IO.File]::WriteAllText((Join-Path $root 'index.html'), $page.Replace('/*JS*/', $js), $utf8)
[IO.File]::WriteAllText((Join-Path $obj 'test.html'), $page.Replace('/*JS*/', $js + "`nconst PALETTE = '" + ($palette -join ' ') + "'.split(' ');`n" + (Read-Text 'test\test.js')), $utf8)
Write-Host ('index.html ' + [int]((Get-Item (Join-Path $root 'index.html')).Length / 1024) + ' KB')

$browser = @("$env:ProgramFiles\Google\Chrome\Application\chrome.exe", "${env:ProgramFiles(x86)}\Google\Chrome\Application\chrome.exe",
  "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe", "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe") |
  Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $browser) { Write-Host 'No Chrome or Edge found, skipped the tests.'; Write-Host 'BUILD OK'; exit 0 }

$url = 'file:///' + (Join-Path $obj 'test.html').Replace('\', '/').Replace(' ', '%20')
function Start-Page($scene, $size, $ms, $extra) {
  $prof = Join-Path $obj "profile_$scene"
  if (Test-Path $prof) { Remove-Item -Recurse -Force $prof -ErrorAction SilentlyContinue }
  $a = @('--headless=new', '--disable-gpu', '--no-first-run', '--mute-audio', '--hide-scrollbars', '--enable-logging=stderr',
    "--user-data-dir=`"$prof`"", "--window-size=$size", "--virtual-time-budget=$ms") + $extra + "`"$url#$scene`""
  $out = Join-Path $obj "$scene.out"
  $p = Start-Process $browser $a -PassThru -NoNewWindow -RedirectStandardOutput $out -RedirectStandardError "$out.err"
  [pscustomobject]@{ scene = $scene; proc = $p; prof = $prof; err = "$out.err" }
}
function Wait-Page($r) {
  if (-not $r.proc.WaitForExit(60000)) { $r.proc.Kill(); Write-Host "$($r.scene) timed out" }
  Select-String -Path $r.err -Pattern 'CONSOLE' -ErrorAction SilentlyContinue | Select-Object -First 5 | ForEach-Object { Write-Host "[$($r.scene)] $($_.Line)" }
  Remove-Item -Recurse -Force $r.prof -ErrorAction SilentlyContinue
}

# The self test and the screenshots don't depend on each other, so run four browsers at a time.
$old = Join-Path $shots '*.png'
Remove-Item $old -ErrorAction SilentlyContinue
$jobs = New-Object Collections.Queue
$jobs.Enqueue(@('self', '1280,800', 3000, @('--dump-dom')))
foreach ($s in @(@('start', '1280,800', 3000), @('few', '1440,900', 3000), @('many', '1440,900', 3000), @('huge', '1280,800', 3000), @('wide', '1920,1000', 3000),
    @('tip', '1440,900', 3000), @('air', '1440,900', 3000), @('peen', '1280,800', 3000), @('brags', '1280,800', 3000), @('card', '1280,800', 2000), @('gear', '1280,800', 2000),
    @('fonts', '1440,900', 3000), @('fits', '1366,768', 6000), @('sheet', '1700,2720', 4000), @('phone', '500,1700', 3000))) {
  $jobs.Enqueue(@($s[0], $s[1], $s[2], @("--screenshot=`"$(Join-Path $shots ($s[0] + '.png'))`"")))
}
while ($jobs.Count) {
  $batch = @()
  while ($jobs.Count -and $batch.Count -lt 4) { $j = $jobs.Dequeue(); $batch += Start-Page $j[0] $j[1] $j[2] $j[3] }
  foreach ($r in $batch) { Wait-Page $r }
}

$dom = [IO.File]::ReadAllText((Join-Path $obj 'self.out'))
$m = [regex]::Match($dom, '<pre id="selftest">\s*SELFTEST([\s\S]*?)ENDTEST')
if (-not $m.Success) { Write-Host 'Self test did not finish.'; exit 1 }
Write-Host $m.Groups[1].Value
if ($m.Groups[1].Value -match 'FAIL') { exit 1 }
Write-Host 'BUILD OK'
