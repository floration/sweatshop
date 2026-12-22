# Runs the self test parts side by side (they share nothing but the exe) and prints their reports.
$parts = 'main', 'rifle', 'pixel', 'character', 'look', 'res', 'hd', 'items', 'lights', 'post'
foreach ($p in $parts) { $f = "test_results\selftest_$p.txt"; if (Test-Path $f) { Remove-Item $f } }
$run = foreach ($p in $parts) { $x = Start-Process -FilePath (Resolve-Path 'gg3d22d.exe') -ArgumentList "--selftest=$p" -PassThru; $null = $x.Handle; $x }
$bad = 0
for ($i = 0; $i -lt $parts.Count; $i++) {
  $run[$i].WaitForExit()
  $f = "test_results\selftest_$($parts[$i]).txt"
  if (Test-Path $f) { Get-Content $f -Encoding UTF8 } else { "[$($parts[$i])] no report" }
  if ($run[$i].ExitCode -ne 0 -or -not (Test-Path $f)) { $bad++ }
}
# Slider handles must be exactly one clean pixel wide in the real screenshot.
Add-Type -AssemblyName System.Drawing
$rows = @(Get-Content 'test_results\selftest_items.txt' -Encoding UTF8 | Where-Object { $_ -like 'slider *' })
$wrong = 0
if ($rows.Count) {
  $bmp = New-Object System.Drawing.Bitmap (Resolve-Path 'test_results\ui_items.png').Path
  foreach ($row in $rows) {
    $f = $row -split ' '; $y = [int]$f[5]
    $px = @(for ($x = [int]$f[3]; $x -le [int]$f[4]; $x++) { $c = $bmp.GetPixel($x, $y); '{0:x2}{1:x2}{2:x2}' -f $c.R, $c.G, $c.B })
    # runs of equal color, left to right: fill, the line, empty field
    $runs = @(); $len = @(); foreach ($p in $px) { if ($runs.Count -and $runs[-1] -eq $p) { $len[-1]++ } else { $runs += $p; $len += 1 } }
    if ($runs.Count -ne 3 -or $runs[1] -ne 'e0a040' -or $len[1] -ne 1 -or $runs[0] -eq $runs[2]) { $wrong++; "FAIL  slider $($f[2]): $($runs -join ' ') / $($len -join ' ')" }
  }
  $bmp.Dispose()
}
if ($wrong -or -not $rows.Count) { $bad++; "FAIL  slider lines: $wrong of $($rows.Count) wrong" } else { "ok    all $($rows.Count) slider lines are exactly 1 px, filled on the left only" }
exit $bad
