# Turns the effect stills into one PNG and compiles every shader in a headless browser. No browser is fine, a bad shader is not.
$ErrorActionPreference = 'Stop'
$here = (Get-Location).Path
Add-Type -AssemblyName System.Drawing
$parts = @(Get-ChildItem 'obj\fx-*.bmp' | Where-Object { $_.Name -match '^fx-\d\d-' } | Sort-Object Name | ForEach-Object { [System.Drawing.Image]::FromFile($_.FullName) })
# the first 8 groups are 3 tiles wide and go under each other, the others are 2 wide and go in pairs
function Join-Parts($list, [int]$across, [string]$file) {
    $w = $list[0].Width; $h = $list[0].Height
    $bmp = New-Object System.Drawing.Bitmap(($w * $across), [int]($h * [Math]::Ceiling($list.Count / $across)))
    $g = [System.Drawing.Graphics]::FromImage($bmp); $i = 0
    foreach ($p in $list) { $g.DrawImage($p, ($i % $across) * $w, [int][Math]::Floor($i / $across) * $h, $w, $h); $i++; $p.Dispose() }
    $bmp.Save((Join-Path $here $file), [System.Drawing.Imaging.ImageFormat]::Png)
}
Join-Parts @($parts[0..7]) 1 'effects\00-all.png'
Join-Parts @($parts[8..($parts.Count - 1)]) 2 'effects\00-all-2.png'

# read the GIFs back with the Windows decoder: all frames have to be there, and two of them go into obj side by side for a look
$gifs = @(Get-ChildItem 'effects\*.gif' | Sort-Object Name | ForEach-Object { [System.Drawing.Image]::FromFile($_.FullName) })
$num = 0
foreach ($p in $gifs) {
    $n = $p.GetFrameCount([System.Drawing.Imaging.FrameDimension]::Time)
    if ($n -ne 24) { Write-Host "effects: a GIF has $n frames instead of 24"; exit 1 }
    $num++; $two = New-Object System.Drawing.Bitmap(($p.Width * 2), $p.Height); $tg = [System.Drawing.Graphics]::FromImage($two)
    for ($f = 0; $f -le 16; $f++) {
        [void]$p.SelectActiveFrame([System.Drawing.Imaging.FrameDimension]::Time, $f)
        if ($f -eq 9) { $tg.DrawImage($p, 0, 0, $p.Width, $p.Height) }
        if ($f -eq 16) { $tg.DrawImage($p, $p.Width, 0, $p.Width, $p.Height) }
    }
    $two.Save((Join-Path $here "obj\look$num.png"), [System.Drawing.Imaging.ImageFormat]::Png); $tg.Dispose(); $two.Dispose(); $p.Dispose()
}

$exe = @("${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe", "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe", "$env:ProgramFiles\Google\Chrome\Application\chrome.exe", "${env:ProgramFiles(x86)}\Google\Chrome\Application\chrome.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $exe) { Write-Host 'effects: no Edge or Chrome here, skipped the shader check'; exit 0 }
$url = 'file:///' + $here.Replace('\', '/').Replace(' ', '%20') + '/effects.html'
$common = @('--headless=new', '--no-first-run', '--disable-extensions', '--use-angle=swiftshader', '--enable-unsafe-swiftshader')
# three separate browsers side by side: the shader test, the page test and a screenshot for a look
function Start-Page($name, $more, $page) {
    Start-Process $exe -PassThru -WindowStyle Hidden -RedirectStandardOutput "obj\$name.txt" -RedirectStandardError "obj\$name-err.txt" -ArgumentList ($common + "--user-data-dir=`"$here\obj\browser-$name`"" + $more + "`"$page`"")
}
$run = @(
    (Start-Page 'fxtest' @('--virtual-time-budget=60000', '--dump-dom') "$url#test"),
    (Start-Page 'gridtest' @('--window-size=1300,900', '--virtual-time-budget=120000', '--dump-dom') "$url#gridtest"),
    (Start-Page 'dialog' @('--window-size=1300,900', '--virtual-time-budget=6000', "--screenshot=`"$here\obj\dialog.png`"") "$url#wave=Level%20Up"))
foreach ($p in $run) { if (-not $p.WaitForExit(60000)) { $run | Where-Object { -not $_.HasExited } | ForEach-Object { $_.Kill() }; Write-Host 'effects: the browser did not finish'; exit 1 } }
# the browser's helper processes can hold the file a little longer, so read it shared and wait for the end of the page
$fail = 0
foreach ($name in 'fxtest', 'gridtest') {
    $out = ''
    for ($i = 0; $i -lt 40 -and $out -notmatch '</html>\s*$'; $i++) {
        if ($i) { Start-Sleep -Milliseconds 250 }
        $fs = New-Object IO.FileStream((Join-Path $here "obj\$name.txt"), [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::ReadWrite)
        $sr = New-Object IO.StreamReader($fs); $out = $sr.ReadToEnd(); $sr.Dispose()
    }
    if ($out -match '<pre id="r">((FXTEST|GRID) OK \d+)') { Write-Host "effects: browser says $($Matches[1])" }
    else { $i = $out.IndexOf('<pre id="r">'); Write-Host ("effects: $name FAILED " + $(if ($i -ge 0) { $out.Substring($i, [Math]::Min(3000, $out.Length - $i)) } else { 'no result' })); $fail = 1 }
}
exit $fail
