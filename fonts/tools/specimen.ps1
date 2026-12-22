# Loads every generated font through GDI+ (fails the build if Windows rejects one) and draws specimen sheets.
# Without -Only it starts one process per genre (a few at a time) and then draws the overview itself.
param([string]$Root = '.', [int]$Only = -1)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
Set-Location -LiteralPath $Root
$here = (Get-Location).Path
New-Item -ItemType Directory -Force -Path 'specimens' | Out-Null

$rows = @(Get-Content -LiteralPath 'manifest.tsv' | Select-Object -Skip 1 | ForEach-Object {
    $c = $_ -split "`t"
    [pscustomobject]@{ G = [int]$c[0]; Genre = $c[1]; Idx = [int]$c[2]; Name = $c[3]; Var = $c[4]; File = $c[5]; Fam = $c[6]; Sty = $c[7]; Dir = $c[8] }
})
$px = [System.Drawing.GraphicsUnit]::Pixel
$white = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(240, 238, 230))
$soft = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(196, 194, 190))
$grey = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(125, 125, 138))
$accent = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, 196, 64))
$label = New-Object System.Drawing.Font('Segoe UI', 15, [System.Drawing.FontStyle]::Regular, $px)
$title = New-Object System.Drawing.Font('Segoe UI', 34, [System.Drawing.FontStyle]::Bold, $px)
$bg = [System.Drawing.Color]::FromArgb(20, 20, 26)
$fmt = New-Object System.Drawing.StringFormat ([System.Drawing.StringFormat]::GenericTypographic)
$fmt.FormatFlags = $fmt.FormatFlags -bor [System.Drawing.StringFormatFlags]::MeasureTrailingSpaces -bor [System.Drawing.StringFormatFlags]::NoWrap

# Draws one line, shrinking it when it would run past the given width. Returns the width used.
function Write-Line($g, $family, $style, [float]$size, [string]$text, $brush, [float]$x, [float]$y, [float]$max) {
    $f = New-Object System.Drawing.Font($family, $size, $style, $px)
    $w = $g.MeasureString($text, $f, 100000, $fmt).Width
    if ($w -gt $max) { $f.Dispose(); $ns = $size * $max / $w; $y += ($size - $ns) * 0.7; $f = New-Object System.Drawing.Font($family, [float]$ns, $style, $px); $w = $max }
    $g.DrawString($text, $f, $brush, $x, $y, $fmt)
    $f.Dispose()
    return $w
}

if ($Only -ge 0) {
    $set = @($rows | Where-Object { $_.G -eq $Only }); $bad = 0
    $pfc = New-Object System.Drawing.Text.PrivateFontCollection
    # Bold sits in its own collection: loaded next to its Regular, GDI+ thickens the Regular instead of using the real Bold.
    $pfb = New-Object System.Drawing.Text.PrivateFontCollection
    foreach ($r in $set) { if ($r.Var -eq 'Bold') { $pfb.AddFontFile((Join-Path $here $r.File)) } else { $pfc.AddFontFile((Join-Path $here $r.File)) } }
    $fam = @{}; $bold = @{}
    foreach ($f in $pfc.Families) { $fam[$f.Name] = $f }
    foreach ($f in $pfb.Families) { $bold[$f.Name] = $f }
    $fonts = @($set | Group-Object Idx | Sort-Object { [int]$_.Name })
    $W = 1800; $RH = 262; $H = 96 + $fonts.Count * $RH
    $bmp = New-Object System.Drawing.Bitmap($W, $H)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAlias
    $g.Clear($bg)
    $g.DrawString("$($set[0].Genre)  -  $($fonts.Count) fonts, 5 cuts each", $title, $accent, 26, 22)
    $reg = [System.Drawing.FontStyle]::Regular
    $extra = '&?!@#$%()+' + (-join [char[]](0xC9, 0xD1, 0xDC, 0xE7, 0xE9, 0xF1, 0xFC, 0xDF, 0x20AC, 0xA3, 0x2122))
    $y = 96
    foreach ($fg in $fonts) {
        $n = $fg.Group[0].Name
        foreach ($r in $fg.Group) {
            $from = if ($r.Var -eq 'Bold') { $bold } else { $fam }
            if (-not $from.ContainsKey($r.Fam)) { Write-Host "FAIL: family '$($r.Fam)' not found in $($r.File)"; $bad++ }
            elseif (-not $from[$r.Fam].IsStyleAvailable([System.Drawing.FontStyle]::($r.Sty))) { Write-Host "FAIL: style $($r.Sty) not in $($r.File)"; $bad++ }
        }
        if ($bad) { break }
        [void](Write-Line $g $fam[$n] $reg 72 "$n 0123456789" $white 30 $y 1000)
        [void](Write-Line $g $fam[$n] $reg 50 'AVATAR Type Wolf' $soft 1090 ($y + 16) 680)
        [void](Write-Line $g $fam[$n] $reg 44 ('ABCDEFGHIJKLMNOPQRSTUVWXYZ abcdefghijklmnopqrstuvwxyz ' + $extra) $soft 30 ($y + 96) 1740)
        $x = 30
        foreach ($r in $fg.Group) {
            $from = if ($r.Var -eq 'Bold') { $bold } else { $fam }
            [void](Write-Line $g $from[$r.Fam] ([System.Drawing.FontStyle]::($r.Sty)) 42 'Level 7 Boss!' $white $x ($y + 158) 325)
            $g.DrawString($r.Var, $label, $grey, $x - 3, $y + 218)
            $x += 350
        }
        $y += $RH
    }
    $bmp.Save((Join-Path $here ("specimens\" + $set[0].Dir + '.png')), [System.Drawing.Imaging.ImageFormat]::Png)
    if ($bad) { exit 1 }
    exit 0
}

# one process per genre, at most 6 at once
$max = [Math]::Min(6, [Math]::Max(1, [Environment]::ProcessorCount - 2)); $run = @(); $all = @()
foreach ($i in @($rows | Select-Object -ExpandProperty G -Unique)) {
    while (@($run | Where-Object { -not $_.HasExited }).Count -ge $max) { Start-Sleep -Milliseconds 60 }
    $p = Start-Process powershell -NoNewWindow -PassThru -ArgumentList '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$PSCommandPath`"", '-Root', "`"$here`"", '-Only', $i
    [void]$p.Handle; $run += $p; $all += $p
}

# overviews: every font name set in itself, one picture for the 16 genres (4 columns of 4) and one for the 10 looks (4 columns of 3)
$pfc = New-Object System.Drawing.Text.PrivateFontCollection
$regs = @($rows | Where-Object { $_.Var -eq 'Regular' })
foreach ($r in $regs) { $pfc.AddFontFile((Join-Path $here $r.File)) }
$fam = @{}
foreach ($f in $pfc.Families) { $fam[$f.Name] = $f }
$hdr = New-Object System.Drawing.Font('Segoe UI', 22, [System.Drawing.FontStyle]::Bold, $px)
function Write-Overview([int]$from, [int]$to, [int]$perCol, [string]$file) {
    $colW = 450; $rowH = 50; $W = 4 * $colW; $H = 40 + $perCol * (11 * $rowH + 26)
    $bmp = New-Object System.Drawing.Bitmap($W, $H)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAlias
    $g.Clear($bg)
    foreach ($gr in ($regs | Where-Object { $_.G -ge $from -and $_.G -le $to } | Group-Object G)) {
        $i = [int]$gr.Name - $from; $x = 20 + [Math]::Floor($i / $perCol) * $colW; $y = 24 + ($i % $perCol) * (11 * $rowH + 26)
        $g.DrawString($gr.Group[0].Genre, $hdr, $accent, $x, $y)
        foreach ($r in $gr.Group) { $y += $rowH; [void](Write-Line $g $fam[$r.Fam] ([System.Drawing.FontStyle]::Regular) 38 $r.Name $white $x $y ($colW - 40)) }
    }
    $bmp.Save((Join-Path $here $file), [System.Drawing.Imaging.ImageFormat]::Png)
}
Write-Overview 0 15 4 'specimens\00-overview.png'
Write-Overview 16 25 3 'specimens\00-overview-looks.png'

# Kerning check: GDI+ ignores kerning, WPF applies it, so AVATAR must come out narrower than its letters added up.
Add-Type -AssemblyName PresentationCore, PresentationFramework, WindowsBase
function Get-TextWidth($face, [string]$text) {
    $ft = New-Object System.Windows.Media.FormattedText($text, [Globalization.CultureInfo]::GetCultureInfo('en-US'), [System.Windows.FlowDirection]::LeftToRight, $face, 1000, [System.Windows.Media.Brushes]::Black)
    return $ft.WidthIncludingTrailingWhitespace
}
$kfail = 0; $kn = 0; $ksum = 0
foreach ($gr in ($regs | Where-Object { $_.Name -in 'Wayfarer', 'Kingsmark', 'Fastbreak', 'Cityplanner', 'Railroad Spike', 'Nebula Soft', 'Pebble', 'Bloodletter' })) {
    $dirUri = 'file:///' + (Split-Path (Join-Path $here $gr.File)).Replace('\', '/') + '/#' + $gr.Fam
    $face = New-Object System.Windows.Media.Typeface($dirUri)
    $sum = 0; foreach ($ch in 'AVATAR'.ToCharArray()) { $sum += Get-TextWidth $face "$ch" }
    $w = Get-TextWidth $face 'AVATAR'; $kn++; $ksum += $sum - $w
    if ($w -ge $sum - 40) { Write-Host "FAIL: no kerning in $($gr.File) ($w vs $sum)"; $kfail++ }
}
if ($kfail) { exit 1 }
Write-Host ("kerning: works in {0} sample fonts, AVATAR tightens by {1:0} units on average" -f $kn, ($ksum / $kn))

$fail = 0
foreach ($p in $all) { $p.WaitForExit(); if ($p.ExitCode -ne 0) { $fail++ } }
if ($fail) { Write-Host "specimen: $fail genres had problems"; exit 1 }
Write-Host "specimen: all $($rows.Count) fonts loaded by Windows, sheets in specimens\"
exit 0
