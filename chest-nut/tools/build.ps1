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
foreach ($f in 'style.css', 'page.html', 'dev.js', 'art.js', 'data.js', 'gear.js', 'game.js') {
  $n = 0
  foreach ($l in (Read-Text "src\$f") -split "`n") {
    $n++
    foreach ($m in [regex]::Matches($l, '(?<!&)#[0-9a-fA-F]{3,8}\b|\b(rgba?|hsla?|color-mix)\(')) {
      if ($palette -cnotcontains $m.Value) { Write-Host "OFF PALETTE src\$f line ${n}: $($m.Value)"; $bad++ }
    }
  }
}
if ($bad) { exit 1 }

# Unpack the UI pack into its own folder under obj\ (names checked, nothing outside it).
Add-Type -AssemblyName System.IO.Compression.FileSystem
Add-Type -AssemblyName System.Drawing
$pack = Join-Path $obj 'uipack'
if (-not (Test-Path $pack)) {
  New-Item -ItemType Directory -Force $pack | Out-Null
  $zip = [IO.Compression.ZipFile]::OpenRead((Join-Path $root 'uploads\Free_Medieval_Fantasy_UI_Pack.zip'))
  foreach ($e in $zip.Entries) {
    if (-not $e.Name -or $e.FullName -match '__MACOSX') { continue }
    $to = [IO.Path]::GetFullPath((Join-Path $pack $e.FullName))
    if (-not $to.StartsWith($pack + '\')) { continue }
    New-Item -ItemType Directory -Force (Split-Path $to) | Out-Null
    [IO.Compression.ZipFileExtensions]::ExtractToFile($e, $to, $true)
  }
  $zip.Dispose()
}
if ($args -contains 'look') {   # numbered, enlarged sheets in obj\look1..3.png, for picking icons
  foreach ($k in 1, 2, 3) {
    $s = New-Object Drawing.Bitmap (Join-Path $pack "Free_Medieval_Fantasy_UI_Pack\icons$k.png")
    $o = New-Object Drawing.Bitmap 1360, 1520
    $g = [Drawing.Graphics]::FromImage($o)
    $g.Clear([Drawing.Color]::FromArgb(120, 130, 160)); $g.InterpolationMode = 'NearestNeighbor'; $g.PixelOffsetMode = 'Half'
    $fn = New-Object Drawing.Font 'Arial', 11
    for ($i = 0; $i -lt 64; $i++) {
      $x = $i % 8; $y = [Math]::Floor($i / 8)
      $g.DrawImage($s, (New-Object Drawing.Rectangle ($x * 170), ($y * 190 + 20), 160, 160), (New-Object Drawing.Rectangle ($x * 32), ($y * 32), 32, 32), 'Pixel')
      $g.DrawString("$k/$($i + 1)", $fn, [Drawing.Brushes]::White, $x * 170, $y * 190)
    }
    $o.Save((Join-Path $obj "look$k.png")); $g.Dispose(); $o.Dispose(); $s.Dispose()
  }
  exit 0
}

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
$js = (@('dev', 'art', 'data', 'gear', 'game') | ForEach-Object { Read-Text "src\$_.js" }) -join "`n"

# Icons the source names go in as palette numbers, each pixel moved to the closest palette color (in Lab).
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System; using System.Collections.Generic; using System.Drawing;
public static class Icons {
  static double[] Lab(Color c) {
    Func<double, double> l = v => { v /= 255; return v <= 0.04045 ? v / 12.92 : Math.Pow((v + 0.055) / 1.055, 2.4); };
    Func<double, double> f = v => v > 0.008856 ? Math.Pow(v, 1 / 3.0) : 7.787 * v + 16 / 116.0;
    double r = l(c.R), g = l(c.G), b = l(c.B);
    double x = f((0.4124 * r + 0.3576 * g + 0.1805 * b) / 0.9505), y = f(0.2126 * r + 0.7152 * g + 0.0722 * b), z = f((0.0193 * r + 0.1192 * g + 0.9505 * b) / 1.089);
    return new[] { 116 * y - 16, 500 * (x - y), 200 * (y - z) };
  }
  public static string Read(Bitmap s, int n, string[] palette) {
    var labs = new List<double[]>();
    foreach (var p in palette) labs.Add(Lab(ColorTranslator.FromHtml(p)));
    var seen = new Dictionary<int, byte>(); var o = new byte[1024]; int ox = (n - 1) % 8 * 32, oy = (n - 1) / 8 * 32;
    for (int i = 0; i < 1024; i++) {
      var c = s.GetPixel(ox + i % 32, oy + i / 32);
      if (c.A < 128) { o[i] = 255; continue; }
      byte k;
      if (!seen.TryGetValue(c.ToArgb(), out k)) {
        var a = Lab(c); double low = 1e9;
        for (int j = 0; j < labs.Count; j++) { double d = 0; for (int q = 0; q < 3; q++) d += (labs[j][q] - a[q]) * (labs[j][q] - a[q]); if (d < low) { low = d; k = (byte)j; } }
        seen[c.ToArgb()] = k;
      }
      o[i] = k;
    }
    return Convert.ToBase64String(o);
  }
}
'@
$sheets = @{}
foreach ($k in '1', '2', '3') { $sheets[$k] = New-Object Drawing.Bitmap (Join-Path $pack "Free_Medieval_Fantasy_UI_Pack\icons$k.png") }
$used = [regex]::Matches($js, "'([123]/\d{1,2})'") | ForEach-Object { $_.Groups[1].Value } | Sort-Object -Unique
$data = $used | ForEach-Object { $k, $n = $_ -split '/'; "'$_':'" + [Icons]::Read($sheets[$k], [int]$n, [string[]]$palette) + "'" }
$sheets.Values | ForEach-Object { $_.Dispose() }
Write-Host "$(@($used).Count) icons from the UI pack"
$js = $js.Replace('/*PALETTE*/[]', "'" + ($palette -join ' ') + "'.split(' ')").Replace('/*SHEET*/{}', "{`n" + ($data -join ",`n") + "`n}")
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
  [pscustomobject]@{ scene = $scene; proc = $p; prof = $prof; err = "$out.err" }
}
function Wait-Page($r) {
  if (-not $r.proc.WaitForExit(60000)) { $r.proc.Kill(); Write-Host "$($r.scene) timed out" }
  Select-String -Path $r.err -Pattern 'CONSOLE' -ErrorAction SilentlyContinue | Where-Object { $_.Line -notmatch 'willReadFrequently' } | Select-Object -First 5 | ForEach-Object { Write-Host "[$($r.scene)] $($_.Line)" }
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
