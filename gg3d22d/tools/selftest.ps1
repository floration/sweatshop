# Runs the self test parts side by side (they share nothing but the exe) and prints their reports.
$parts = 'main', 'rifle', 'pixel', 'character', 'look', 'res', 'hd', 'items'
foreach ($p in $parts) { $f = "test_results\selftest_$p.txt"; if (Test-Path $f) { Remove-Item $f } }
$run = foreach ($p in $parts) { $x = Start-Process -FilePath (Resolve-Path 'gg3d22d.exe') -ArgumentList "--selftest=$p" -PassThru; $null = $x.Handle; $x }
$bad = 0
for ($i = 0; $i -lt $parts.Count; $i++) {
  $run[$i].WaitForExit()
  $f = "test_results\selftest_$($parts[$i]).txt"
  if (Test-Path $f) { Get-Content $f -Encoding UTF8 } else { "[$($parts[$i])] no report" }
  if ($run[$i].ExitCode -ne 0 -or -not (Test-Path $f)) { $bad++ }
}
exit $bad
