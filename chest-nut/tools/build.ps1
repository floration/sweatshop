# Folds src/ into one index.html, then checks it in a headless browser (own profile, no window).
$ErrorActionPreference = 'Stop'
# Somebody is using this computer: everything started from here stays on half of the processor, 10 threads at most, and even there anything else goes first.
$cores = [Environment]::ProcessorCount; $few = [Math]::Min(10, [Math]::Max(1, [int][Math]::Floor($cores / 2)))
$me = [Diagnostics.Process]::GetCurrentProcess(); $me.PriorityClass = 'Idle'
if ($cores -lt 63) { $me.ProcessorAffinity = [IntPtr][long]((([long]1 -shl $few) - 1) -shl ($cores - $few)) }      # the last ones; browsers inherit both
Write-Host "using $few of $cores threads, lowest priority, cores mask $($me.ProcessorAffinity)"
$root = Split-Path $PSScriptRoot
$obj = Join-Path $root 'obj'
$shots = Join-Path $obj 'shots'
New-Item -ItemType Directory -Force $shots | Out-Null
function Read-Text($p) { [IO.File]::ReadAllText((Join-Path $root $p)) }

# Only colors from tools\palette.txt are allowed in the game.
$palette = [regex]::Matches((Read-Text 'tools\palette.txt'), '#[0-9a-f]{6}') | ForEach-Object { $_.Value }
$bad = 0
foreach ($f in 'style.css', 'page.html', 'dev.js', 'art.js', 'fx.js', 'notes.js', 'picks.js', 'racks.js', 'maps.js', 'data.js', 'gear.js', 'world.js', 'game.js', 'atlas.js', 'heads.js', 'slots.js', 'hover.js', 'worlddev.js') {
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
$js = (@('dev', 'art', 'fx', 'notes', 'picks', 'racks', 'maps', 'data', 'gear', 'world', 'game', 'atlas', 'heads', 'slots', 'hover', 'worlddev') | ForEach-Object { Read-Text "src\$_.js" }) -join "`n"

# All files share one scope: a second function with the same name would silently replace the first.
$twice = [regex]::Matches($js, '(?m)^(?:async )?function (\w+)') | ForEach-Object { $_.Groups[1].Value } | Group-Object -CaseSensitive | Where-Object { $_.Count -gt 1 }
if ($twice) { $twice | ForEach-Object { Write-Host "BUILD FAILED: $($_.Count) functions called $($_.Name)" }; exit 1 }

# Everything in art\ goes in as it is: tools\render.py already put it on the palette.
$data = Get-ChildItem (Join-Path $root 'art') -Filter *.png | Sort-Object Name | ForEach-Object { "'$($_.BaseName)':'" + [Convert]::ToBase64String([IO.File]::ReadAllBytes($_.FullName)) + "'" }
Write-Host "$(@($data).Count) renders from art"
$js = $js.Replace('/*PALETTE*/[]', "'" + ($palette -join ' ') + "'.split(' ')").Replace('/*ART*/{}', "{`n" + ($data -join ",`n") + "`n}")
$js = $js.Replace('/*FONTS*/[]', "[`n" + ($fonts -join ",`n") + "`n]")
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
function Start-Page($scene, $size, $ms, $extra) {
  $prof = Join-Path $obj "profile_$scene"
  if (Test-Path $prof) { Remove-Item -Recurse -Force $prof -ErrorAction SilentlyContinue }
  $a = @('--headless=new', '--disable-gpu', '--no-first-run', '--mute-audio', '--hide-scrollbars', '--enable-logging=stderr',
    "--user-data-dir=`"$prof`"", "--window-size=$size", "--virtual-time-budget=$ms") + $extra + "`"$url#$scene`""
  $out = Join-Path $obj "$scene.out"
  $p = Start-Process $browser $a -PassThru -NoNewWindow -RedirectStandardOutput $out -RedirectStandardError "$out.err"
  [pscustomobject]@{ scene = $scene; proc = $p; prof = $prof; err = "$out.err"; out = $out; began = Get-Date; job = @($scene, $size, $ms, $extra) }
}
# Now and then a browser delivers its picture and then forgets to quit, so the result counts, not the exit.
function Test-Written($r) {
  if ($r.scene -eq 'self') { return [bool](Select-String -Path $r.out -Pattern '^ENDTEST' -Quiet -ErrorAction SilentlyContinue) }
  [bool](Select-String -Path $r.err -Pattern 'bytes written to file' -Quiet -ErrorAction SilentlyContinue)
}
$tries = @{}
function Wait-Page($r) {
  if (-not $r.proc.HasExited) { try { $r.proc.Kill() } catch {} }     # it may be on its way out already
  # The browser runs on a sped up clock that can run out before the pictures are decoded: then it goes again.
  $first = Select-String -Path $r.err -Pattern 'SCENE DONE|bytes written to file' | Select-Object -First 1
  if (-not (Test-Written $r) -or -not $first -or $first.Line -notmatch 'SCENE DONE') {
    $tries[$r.scene]++
    if ($tries[$r.scene] -lt 4) { $jobs.Enqueue($r.job) } else { Write-Host "FAIL $($r.scene) never got going"; $script:late = $true }
    return
  }
  Select-String -Path $r.err -Pattern 'CONSOLE' -ErrorAction SilentlyContinue | Where-Object { $_.Line -notmatch 'willReadFrequently|SCENE DONE' } | Select-Object -First 5 | ForEach-Object { Write-Host "[$($r.scene)] $($_.Line)" }
  Remove-Item -Recurse -Force $r.prof -ErrorAction SilentlyContinue
}

# The self test and the screenshots don't depend on each other, so up to four browsers go at once, never more.
$most = [Math]::Max(1, [Math]::Min(4, [int][Math]::Floor($few / 2)))
$old = Join-Path $shots '*.png'
Remove-Item $old -ErrorAction SilentlyContinue
$jobs = New-Object Collections.Queue
$jobs.Enqueue(@('self', '1280,800', 3000, @('--dump-dom')))
foreach ($s in @(@('start', '1280,800', 3000), @('few', '1440,900', 3000), @('many', '1440,900', 3000), @('huge', '1280,800', 3000), @('wide', '1920,1000', 3000), @('uhd', '3840,2160', 3000, '.jpg'), @('uhd150', '2560,1440', 3000, '.jpg', '--force-device-scale-factor=1.5'),
    @('lay', '1280,720', 3000, '.jpg', '--force-device-scale-factor=3'), @('laywin', '1280,640', 3000, '.jpg', '--force-device-scale-factor=2'), @('laywide', '1720,720', 3000, '.jpg', '--force-device-scale-factor=2'), @('board', '2560,1440', 3000),
    @('hd', '1280,720', 3000), @('hdlow', '1280,600', 3000), @('hdmid', '1366,650', 3000), @('hdtip', '1280,600', 3000), @('tip', '1440,900', 3000), @('hover', '1440,900', 3000), @('air', '1440,900', 3000), @('order', '1440,900', 3000), @('hoverdev', '1440,900', 3000), @('hoverbag', '1280,720', 3000), @('bagmats', '1280,720', 3000), @('bagfood', '1440,900', 3000), @('bagodd', '1440,900', 3000), @('baggear', '1920,1000', 3000), @('hoverbig', '1530,800', 3000), @('card', '1280,800', 2000), @('gear', '1280,800', 2000), @('items', '1440,900', 3000), @('items2', '1020,2200', 3000), @('items3', '1020,2600', 3000), @('items4', '1020,3000', 3000), @('items5', '1020,3500', 3000), @('items6', '1020,2400', 3000), @('items7', '1020,2400', 3000), @('items8', '1020,1600', 3000), @('items9', '1020,3500', 3000), @('items11', '1020,2500', 3000), @('items12', '1020,4200', 3000), @('items13', '1020,1450', 3000), @('items14', '1020,2160', 3000), @('items15', '1020,1200', 3000), @('changes', '1640,2300', 3000), @('chests', '1440,900', 3000), @('chests2', '1220,2200', 3000), @('mobs', '1920,1000', 3000), @('maps', '1920,1000', 3000), @('maps2', '1220,12800', 3000), @('map_spider', '1920,1000', 3000), @('map_blood', '1920,1000', 3000), @('map_pyramid', '1920,1000', 3000), @('map_temple', '1920,1000', 3000), @('map_oasis', '1920,1000', 3000), @('map_mist', '1920,1000', 3000), @('map_snow', '1920,1000', 3000), @('map_forest', '1920,1000', 3000), @('map_jungle', '1920,1000', 3000), @('map_swamp', '1920,1000', 3000), @('map_lava', '1920,1000', 3000), @('map_desert', '1920,1000', 3000), @('map_prison', '1920,1000', 3000), @('ui', '1920,1000', 3000), @('ui2', '1020,4300', 3000), @('notes', '1440,900', 3000), @('mobs2', '1520,2000', 3000), @('mobs3', '1520,7100', 3000), @('mobs4', '1520,1700', 3000), @('mobs5', '1520,1700', 3000), @('items10', '1020,4300', 3000), @('pull', '1440,900', 3000), @('drops', '1280,720', 3000), @('dropno', '1440,900', 3000), @('dropbig', '1920,1000', 3000), @('heads', '1500,1130', 3000), @('worn1', '1460,1610', 3000), @('worn2', '1460,1080', 3000), @('worn3', '1460,1790', 3000), @('grips', '1900,1290', 3000), @('fit', '1280,800', 3000), @('slots', '1280,720', 3000),
    @('fonts', '1440,900', 3000), @('fits', '1366,768', 6000), @('sheet', '1700,2720', 4000), @('thin', '800,720', 3000), @('framed', '1920,1080', 3000), @('framedlow', '1440,600', 3000), @('zonemap', '1280,720', 3000), @('zonelow', '1280,600', 3000), @('zonenew', '1440,900', 3000), @('zonego', '1280,720', 3000), @('zonedev', '1280,720', 3000), @('lootdev', '1440,900', 3000), @('lootlow', '1280,720', 3000), @('world1', '1440,900', 3000), @('world2', '1440,900', 3000), @('world3', '1440,900', 3000),
    @('fx0', '1440,900', 3000), @('fx12', '1440,900', 3000), @('fx2', '1440,900', 3000), @('fx3', '1440,900', 3000), @('fx4', '1440,900', 3000), @('fx5', '1440,900', 3000),
    @('fx6', '1440,900', 3000), @('fx7', '1440,900', 3000), @('fx8', '1440,900', 3000), @('fx9', '1440,900', 3000), @('fx10', '1440,900', 3000), @('fx11', '1440,900', 3000))) {     # one per post preset, except Off (fx1)
  $kind = if ($s.Count -gt 3) { $s[3] } else { '.png' }      # the 4K ones are .jpg, as .png they are too big to send
  $flags = @("--screenshot=`"$(Join-Path $shots ($s[0] + $kind))`"") + @($s | Select-Object -Skip 4)
  $jobs.Enqueue(@($s[0], $s[1], $s[2], $flags))
}
$clock = [Diagnostics.Stopwatch]::StartNew(); $all = $jobs.Count
$going = @()
while ($jobs.Count -or $going.Count) {
  while ($jobs.Count -and $going.Count -lt $most) { $j = $jobs.Dequeue(); $going += Start-Page $j[0] $j[1] $j[2] $j[3] }
  $done = @($going | Where-Object { $age = ((Get-Date) - $_.began).TotalSeconds; $_.proc.HasExited -or $age -gt 90 -or ($age -gt 3 -and (Test-Written $_)) })     # they take 2 to 4
  foreach ($r in $done) { Wait-Page $r }
  $going = @($going | Where-Object { $done -notcontains $_ })
  if (-not $done.Count) { Start-Sleep -Milliseconds 50 }
}
Write-Host ("$all pages,$most at a time, {0:n0} s, went again: $(@($tries.Keys | ForEach-Object { "$_ x$($tries[$_])" }) -join ', ')" -f $clock.Elapsed.TotalSeconds)

$dom = Get-Content (Join-Path $obj 'self.out') -Raw -Encoding UTF8      # unlike ReadAllText, fine with a browser still holding it
$m = [regex]::Match($dom, '<pre id="selftest">\s*SELFTEST([\s\S]*?)ENDTEST')
if (-not $m.Success) { Write-Host 'Self test did not finish.'; exit 1 }
Write-Host $m.Groups[1].Value
if ($late -or $m.Groups[1].Value -match 'FAIL') { exit 1 }
Write-Host 'BUILD OK'
