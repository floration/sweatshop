# Turns the effect stills into one PNG and compiles every shader in a headless browser. No browser is fine, a bad shader is not.
$ErrorActionPreference = 'Stop'
$here = (Get-Location).Path
Add-Type -AssemblyName System.Drawing
$parts = @(Get-ChildItem 'obj\fx-*.bmp' | Sort-Object Name | ForEach-Object { [System.Drawing.Image]::FromFile($_.FullName) })
$h = ($parts | Measure-Object Height -Sum).Sum
$bmp = New-Object System.Drawing.Bitmap($parts[0].Width, [int]$h)
$g = [System.Drawing.Graphics]::FromImage($bmp); $y = 0
foreach ($p in $parts) { $g.DrawImage($p, 0, $y, $p.Width, $p.Height); $y += $p.Height; $p.Dispose() }
$bmp.Save((Join-Path $here 'effects\00-all.png'), [System.Drawing.Imaging.ImageFormat]::Png)

# read the GIFs back with the Windows decoder: all frames have to be there and the last one goes into obj for a look
$gifs = @(Get-ChildItem 'effects\*.gif' | Sort-Object Name | ForEach-Object { [System.Drawing.Image]::FromFile($_.FullName) })
$g.Clear([System.Drawing.Color]::Black); $y = 0
foreach ($p in $gifs) {
    $n = $p.GetFrameCount([System.Drawing.Imaging.FrameDimension]::Time)
    if ($n -ne 24) { Write-Host "effects: a GIF has $n frames instead of 24"; exit 1 }
    for ($f = 0; $f -le 20; $f++) { [void]$p.SelectActiveFrame([System.Drawing.Imaging.FrameDimension]::Time, $f) }
    $g.DrawImage($p, 0, $y, $p.Width, $p.Height); $y += $p.Height; $p.Dispose()
}
$bmp.Save((Join-Path $here 'obj\gif20.png'), [System.Drawing.Imaging.ImageFormat]::Png)

$exe = @("${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe", "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe", "$env:ProgramFiles\Google\Chrome\Application\chrome.exe", "${env:ProgramFiles(x86)}\Google\Chrome\Application\chrome.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $exe) { Write-Host 'effects: no Edge or Chrome here, skipped the shader check'; exit 0 }
$url = 'file:///' + $here.Replace('\', '/').Replace(' ', '%20') + '/effects.html'
$common = @('--headless=new', '--no-first-run', '--disable-extensions', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', "--user-data-dir=`"$here\obj\browser`"")
function Start-Page($more, $page) {
    $p = Start-Process $exe -PassThru -WindowStyle Hidden -RedirectStandardOutput 'obj\fxtest.txt' -RedirectStandardError 'obj\fxerr.txt' -ArgumentList ($common + $more + "`"$page`"")
    if (-not $p.WaitForExit(60000)) { $p.Kill(); Write-Host 'effects: the browser did not finish'; exit 1 }
}
Start-Page @('--virtual-time-budget=60000', '--dump-dom') "$url#test"
# the browser's helper processes can hold the file a little longer, so read it shared and wait for the end of the page
$out = ''
for ($i = 0; $i -lt 40 -and $out -notmatch '</html>'; $i++) {
    if ($i) { Start-Sleep -Milliseconds 250 }
    $fs = New-Object IO.FileStream((Join-Path $here 'obj\fxtest.txt'), [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::ReadWrite)
    $sr = New-Object IO.StreamReader($fs); $out = $sr.ReadToEnd(); $sr.Dispose()
}
if ($out -match '(?s)<pre id="r">(FXTEST OK \d+)') { Write-Host "effects: browser says $($Matches[1])" }
else { $i = $out.IndexOf('<pre id="r">'); Write-Host ('effects: shader check FAILED ' + $(if ($i -ge 0) { $out.Substring($i, [Math]::Min(3000, $out.Length - $i)) } else { 'no result' })); exit 1 }
Start-Page @('--window-size=1300,900', '--virtual-time-budget=6000', "--screenshot=`"$here\obj\page.png`"") "$url#Materials=Quest%2012"
Start-Page @('--window-size=1300,900', '--virtual-time-budget=6000', "--screenshot=`"$here\obj\dialog.png`"") "$url#gold=Level%20Up"
exit 0
