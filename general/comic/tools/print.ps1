# Prints comic\book.html to one PDF and ten pictures with a headless browser at idle priority.
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot; $obj = Join-Path $root 'obj'; $out = Join-Path $root 'pages'
New-Item -ItemType Directory -Force $obj, $out | Out-Null
$browser = @("$env:ProgramFiles\Google\Chrome\Application\chrome.exe", "${env:ProgramFiles(x86)}\Google\Chrome\Application\chrome.exe",
  "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe", "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $browser) { Write-Host 'No Chrome or Edge found, the comic is not printed.'; exit 0 }
$page = 'file:///' + ((Join-Path $root 'book.html') -replace '\\', '/' -replace ' ', '%20')
function Invoke-Browser($more, $file) {
  if (Test-Path $file) { Remove-Item $file }
  $a = @('--headless=new', '--disable-gpu', '--no-first-run', '--hide-scrollbars', '--allow-file-access-from-files', '--force-device-scale-factor=1', '--virtual-time-budget=15000', '--enable-logging=stderr', "--user-data-dir=`"$obj\profile`"") + $more
  $p = Start-Process $browser -ArgumentList $a -PassThru -NoNewWindow -RedirectStandardOutput "$obj\print.txt" -RedirectStandardError "$obj\print.err"
  try { $p.PriorityClass = 'Idle'; $p.ProcessorAffinity = 0xFF } catch {}
  if (-not $p.WaitForExit(120000)) { & taskkill /T /F /PID $p.Id | Out-Null; throw "browser hung on $file" }
  Get-Content "$obj\print.err" | Where-Object { $_ -match 'MISSING|Uncaught' } | ForEach-Object { Write-Host $_ }
  if (-not (Test-Path $file)) { throw "no $file" }
}
Add-Type -AssemblyName System.Drawing
$codec = [Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object { $_.MimeType -eq 'image/jpeg' }; $q = New-Object Drawing.Imaging.EncoderParameters 1; $q.Param[0] = New-Object Drawing.Imaging.EncoderParameter ([Drawing.Imaging.Encoder]::Quality), 88L
foreach ($n in 1..10) {
  $png = "$obj\page$n.png"; Invoke-Browser @('--window-size=1650,2550', "--screenshot=`"$png`"", "`"$page`?page=$n`"") $png
  $b = [Drawing.Image]::FromFile($png); $b.Save(('{0}\page_{1:00}.jpg' -f $out, $n), $codec, $q); $b.Dispose()
}
Invoke-Browser @('--no-pdf-header-footer', "--print-to-pdf=`"$root\the_pie_in_the_sky.pdf`"", "`"$page`"") "$root\the_pie_in_the_sky.pdf"
Write-Host ('comic: the_pie_in_the_sky.pdf, {0:0.0} MB' -f ((Get-Item "$root\the_pie_in_the_sky.pdf").Length / 1MB))
exit 0
