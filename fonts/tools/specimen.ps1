# Loads every generated font through GDI+ (fails the build if Windows rejects one) and draws specimen sheets.
param([string]$Root = '.')
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
Set-Location -LiteralPath $Root

$rows = @(Get-Content -LiteralPath 'manifest.tsv' | Select-Object -Skip 1 | ForEach-Object {
    $c = $_ -split "`t"
    [pscustomobject]@{ G = [int]$c[0]; Genre = $c[1]; Idx = [int]$c[2]; Name = $c[3]; Var = $c[4]; File = $c[5]; Fam = $c[6]; Sty = $c[7]; Dir = $c[8] }
})
New-Item -ItemType Directory -Force -Path 'specimens' | Out-Null

$px = [System.Drawing.GraphicsUnit]::Pixel
$white = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(240, 238, 230))
$grey = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(125, 125, 138))
$accent = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(255, 196, 64))
$label = New-Object System.Drawing.Font('Segoe UI', 15, [System.Drawing.FontStyle]::Regular, $px)
$title = New-Object System.Drawing.Font('Segoe UI', 34, [System.Drawing.FontStyle]::Bold, $px)
$bg = [System.Drawing.Color]::FromArgb(20, 20, 26)
$bad = 0
$keep = New-Object System.Collections.ArrayList
$overview = New-Object System.Collections.ArrayList

foreach ($gr in ($rows | Group-Object G | Sort-Object { [int]$_.Name })) {
    $pfc = New-Object System.Drawing.Text.PrivateFontCollection
    [void]$keep.Add($pfc)
    foreach ($r in $gr.Group) { $pfc.AddFontFile((Join-Path (Get-Location).Path $r.File)) }
    $fam = @{}
    foreach ($f in $pfc.Families) { $fam[$f.Name] = $f }
    $fonts = @($gr.Group | Group-Object Idx | Sort-Object { [int]$_.Name })
    $W = 1800; $H = 96 + $fonts.Count * 196
    $bmp = New-Object System.Drawing.Bitmap($W, $H)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAlias
    $g.Clear($bg)
    $g.DrawString("$($gr.Group[0].Genre)  -  $($fonts.Count) fonts, 5 cuts each", $title, $accent, 26, 22)
    $y = 96
    $names = New-Object System.Collections.ArrayList
    foreach ($fg in $fonts) {
        $x = 30
        foreach ($r in $fg.Group) {
            $st = [System.Drawing.FontStyle]::($r.Sty)
            if (-not $fam.ContainsKey($r.Fam)) { Write-Host "FAIL: family '$($r.Fam)' not found in $($r.File)"; $bad++; continue }
            if (-not $fam[$r.Fam].IsStyleAvailable($st)) { Write-Host "FAIL: style $($r.Sty) not in $($r.File)"; $bad++; continue }
            if ($r.Var -eq 'Regular') {
                $big = New-Object System.Drawing.Font($fam[$r.Fam], 60, $st, $px)
                $g.DrawString("$($r.Name): The quick brown fox 0123456789", $big, $white, 24, $y)
                [void]$names.Add(@($r.Name, $fam[$r.Fam]))
            }
            $f = New-Object System.Drawing.Font($fam[$r.Fam], 40, $st, $px)
            $txt = 'Level 7 Boss!'
            $sz = $g.MeasureString($txt, $f)
            $g.DrawString($txt, $f, $white, $x, $y + 92)
            $g.DrawString($r.Var, $label, $grey, $x + 4, $y + 150)
            $x += [Math]::Max([int]$sz.Width, 120) + 34
            $f.Dispose()
        }
        $y += 196
    }
    $out = Join-Path (Get-Location).Path ("specimens\" + $gr.Group[0].Dir + '.png')
    $bmp.Save($out, [System.Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose(); $bmp.Dispose()
    [void]$overview.Add(@($gr.Group[0].Genre, $names))
}

# overview: every font name set in itself, 4 columns of 4 genres
$colW = 450; $rowH = 46
$W = 4 * $colW; $H = 40 + 4 * (11 * $rowH + 26)
$bmp = New-Object System.Drawing.Bitmap($W, $H)
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.TextRenderingHint = [System.Drawing.Text.TextRenderingHint]::AntiAlias
$g.Clear($bg)
$hdr = New-Object System.Drawing.Font('Segoe UI', 22, [System.Drawing.FontStyle]::Bold, $px)
for ($i = 0; $i -lt $overview.Count; $i++) {
    $col = [Math]::Floor($i / 4); $blk = $i % 4
    $x = 20 + $col * $colW; $y = 24 + $blk * (11 * $rowH + 26)
    $g.DrawString($overview[$i][0], $hdr, $accent, $x, $y)
    $yy = $y + $rowH
    foreach ($n in $overview[$i][1]) {
        $f = New-Object System.Drawing.Font($n[1], 32, [System.Drawing.FontStyle]::Regular, $px)
        $g.DrawString($n[0], $f, $white, (New-Object System.Drawing.RectangleF($x, $yy, ($colW - 24), $rowH)))
        $f.Dispose()
        $yy += $rowH
    }
}
$bmp.Save((Join-Path (Get-Location).Path 'specimens\00-overview.png'), [System.Drawing.Imaging.ImageFormat]::Png)

if ($bad -gt 0) { Write-Host "specimen: $bad problems"; exit 1 }
Write-Host "specimen: all $($rows.Count) fonts loaded by Windows, sheets in specimens\"
exit 0
