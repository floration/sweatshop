# Draws assets\icon.ico: a shaded cube turning into flat pixels.
Add-Type -AssemblyName System.Drawing
$n = 64
$b = New-Object Drawing.Bitmap $n, $n
$g = [Drawing.Graphics]::FromImage($b)
$g.Clear([Drawing.Color]::FromArgb(255, 29, 30, 34))
function Fill($hex, $pts) { $br = New-Object Drawing.SolidBrush ([Drawing.ColorTranslator]::FromHtml($hex)); $g.FillPolygon($br, [Drawing.Point[]]$pts); $br.Dispose() }
function Pt($x, $y) { New-Object Drawing.Point $x, $y }
Fill '#f4c878' @((Pt 32 8), (Pt 54 20), (Pt 32 32), (Pt 10 20))
Fill '#e0a040' @((Pt 10 20), (Pt 32 32), (Pt 32 56), (Pt 10 44))
foreach ($r in 0..3) { foreach ($c in 0..2) { if (($r + $c) % 2 -eq 0) { $br = New-Object Drawing.SolidBrush ([Drawing.ColorTranslator]::FromHtml('#9a6420')); $g.FillRectangle($br, 34 + $c * 7, 30 + $r * 7 - $c * 3, 6, 6); $br.Dispose() } } }
$g.Dispose()
$ms = New-Object IO.MemoryStream; $b.Save($ms, [Drawing.Imaging.ImageFormat]::Png); $png = $ms.ToArray()
$o = New-Object IO.MemoryStream; $w = New-Object IO.BinaryWriter $o
$w.Write([uint16]0); $w.Write([uint16]1); $w.Write([uint16]1)
$w.Write([byte]$n); $w.Write([byte]$n); $w.Write([uint16]0); $w.Write([uint16]1); $w.Write([uint16]32); $w.Write([uint32]$png.Length); $w.Write([uint32]22)
$w.Write($png); $w.Flush()
[IO.File]::WriteAllBytes((Join-Path (Get-Location) 'assets\icon.ico'), $o.ToArray())
