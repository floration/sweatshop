# Fetches the compiler for the Linux version into obj\zig (Zig, it cross-compiles C++ without anything else installed).
# With -Test also a Linux ffmpeg into obj\ffmpeg, for the self test in WSL. Everything is checked against its published hash.
param([switch]$Test)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = 'Tls12'
$obj = Join-Path (Split-Path $PSScriptRoot) 'obj'

function Get-Checked($url, $hash, $file) {
  Invoke-WebRequest -UseBasicParsing $url -OutFile $file
  if ((Get-FileHash $file -Algorithm SHA256).Hash -ne $hash) { Remove-Item $file; throw "wrong hash: $url" }
}

if (-not (Test-Path "$obj\zig\zig.exe")) {
  Write-Host 'Fetching Zig'
  $zig = (Invoke-RestMethod 'https://ziglang.org/download/index.json').'0.15.2'.'x86_64-windows'
  Get-Checked $zig.tarball $zig.shasum "$obj\zig.zip"
  if (Test-Path "$obj\zig_new") { Remove-Item -Recurse -Force "$obj\zig_new" }
  Expand-Archive "$obj\zig.zip" "$obj\zig_new"
  Move-Item (Get-ChildItem "$obj\zig_new" -Directory)[0].FullName "$obj\zig"
  Remove-Item -Recurse "$obj\zig_new", "$obj\zig.zip"
}
if ($Test -and -not (Test-Path "$obj\ffmpeg\ffmpeg.tar.xz")) {
  Write-Host 'Fetching ffmpeg for the test'
  $base = 'https://github.com/BtbN/FFmpeg-Builds/releases/download/latest'
  New-Item -ItemType Directory -Force "$obj\ffmpeg" | Out-Null
  Invoke-WebRequest -UseBasicParsing "$base/checksums.sha256" -OutFile "$obj\ffmpeg\sums.txt"
  $line = Get-Content "$obj\ffmpeg\sums.txt" | Where-Object { $_ -match 'n[78]\.\d-latest-linux64-gpl-\d\.\d\.tar\.xz' } | Select-Object -First 1
  $hash, $name = $line -split '\s+\*?', 2
  Get-Checked "$base/$($name -replace '^\./')" $hash "$obj\ffmpeg\ffmpeg.tar.xz"
  Write-Host $name
}
