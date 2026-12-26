# Writes src\vp8_tables.inc: the number tables of the WebP format, taken from the published standards
# (RFC 6386 and RFC 9649), so nobody has to type a thousand numbers. build.bat runs it only when that file is missing.
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = 'Tls12'
$top = Split-Path $PSScriptRoot
New-Item -ItemType Directory -Force "$top\obj\spec" | Out-Null

function Get-Spec($n) {
  $file = "$top\obj\spec\rfc$n.txt"
  if (-not (Test-Path $file)) { Invoke-WebRequest -UseBasicParsing "https://www.rfc-editor.org/rfc/rfc$n.txt" -OutFile $file }
  # page breaks put a footer and a header with numbers in them into the middle of the tables
  $lines = [IO.File]::ReadAllLines($file) | Where-Object { $_ -notmatch '\[Page \d+\]\s*$' -and $_ -notmatch '^RFC \d+ ' }
  ($lines -join "`n") -replace "`f", ''
}
function Get-Table($text, $name, $type, $count, $as) {
  foreach ($m in [regex]::Matches($text, "$name\s*(\[[^\]]*\]\s*)+=?\s*\{(?<body>[^;]*)\}\s*;")) {
    $body = $m.Groups['body'].Value -replace '(?s)/\*.*?\*/', ' ' -replace '//[^\n]*', ' '
    $n = [regex]::Matches($body, '-?\b\d+\b') | ForEach-Object { $_.Value }
    if ($n.Count -eq $count) {
      $out = "static const $type $as[$count] = {`n"
      for ($i = 0; $i -lt $count; $i += 22) { $out += '    ' + ($n[$i..([Math]::Min($i + 21, $count - 1))] -join ', ') + ",`n" }
      return $out + "};`n"
    }
    Write-Host "$name has $($n.Count) numbers here, not $count"
  }
  throw "no table $name"
}

$vp8 = Get-Spec 6386
$webp = Get-Spec 9649
$s = "// Written by tools\webp_tables.ps1 out of RFC 6386 (VP8) and RFC 9649 (WebP).`n"
$s += Get-Table $vp8 'dc_qlookup' 'uint8_t' 128 'kDcQuant'
$s += Get-Table $vp8 'ac_qlookup' 'uint16_t' 128 'kAcQuant'
$s += Get-Table $vp8 'coeff_update_probs' 'uint8_t' 1056 'kCoeffUpdate'
$s += Get-Table $vp8 'default_coeff_probs' 'uint8_t' 1056 'kCoeffDefault'
$s += Get-Table $vp8 'kf_bmode_probs?' 'uint8_t' 900 'kSubModeProbs'
# the 120 near distances of lossless WebP are written as (x, y), row after row
$at = $webp.IndexOf('(0, 1),  (1, 0)')
if ($at -lt 0) { throw 'no distance map' }
$pairs = [regex]::Matches($webp.Substring($at, 4000), '\((-?\d+),\s*(-?\d+)\)')
if ($pairs.Count -lt 120) { throw "only $($pairs.Count) distances" }
$s += "static const int8_t kNear[120][2] = {`n"
for ($i = 0; $i -lt 120; $i += 12) { $s += '    ' + ((0..11 | ForEach-Object { '{' + $pairs[$i + $_].Groups[1].Value + ', ' + $pairs[$i + $_].Groups[2].Value + '}' }) -join ', ') + ",`n" }
$s += "};`n"
[IO.File]::WriteAllText("$top\src\vp8_tables.inc", $s)
Write-Host 'src\vp8_tables.inc written'
