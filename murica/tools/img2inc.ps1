# img2inc.ps1 <in.png> <out.inc> - turns a picture into "width, height, 0xAARRGGBB, ..." for a C array (used by build.bat)
param([string]$in, [string]$out)
Add-Type -AssemblyName System.Drawing
$b = New-Object System.Drawing.Bitmap((Resolve-Path $in).Path)
$w = $b.Width; $h = $b.Height
$r = New-Object System.Drawing.Rectangle(0, 0, $w, $h)
$d = $b.LockBits($r, [System.Drawing.Imaging.ImageLockMode]::ReadOnly, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
$n = $d.Stride * $h
$bytes = New-Object byte[] $n
[System.Runtime.InteropServices.Marshal]::Copy($d.Scan0, $bytes, 0, $n)
$stride = $d.Stride
$b.UnlockBits($d); $b.Dispose()
$sb = New-Object System.Text.StringBuilder
[void]$sb.Append("$w,$h,`n")
for ($y = 0; $y -lt $h; $y++) {
  for ($x = 0; $x -lt $w; $x++) {
    $o = $y * $stride + $x * 4
    $v = [uint32]$bytes[$o] + ([uint32]$bytes[$o + 1] * 256) + ([uint32]$bytes[$o + 2] * 65536) + ([uint32]$bytes[$o + 3] * 16777216)
    [void]$sb.Append('0x').Append($v.ToString('x8')).Append(',')
  }
  [void]$sb.Append("`n")
}
[IO.File]::WriteAllText((Join-Path (Get-Location) $out), $sb.ToString())
