# Fetches the compiler for the Linux version into obj\zig (Zig, it cross-compiles C++ without anything else installed)
# and checks it against its published hash.
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = 'Tls12'
$obj = Join-Path (Split-Path $PSScriptRoot) 'obj'
Write-Host 'Fetching Zig'
$zig = (Invoke-RestMethod 'https://ziglang.org/download/index.json').'0.15.2'.'x86_64-windows'
Invoke-WebRequest -UseBasicParsing $zig.tarball -OutFile "$obj\zig.zip"
if ((Get-FileHash "$obj\zig.zip" -Algorithm SHA256).Hash -ne $zig.shasum) { Remove-Item "$obj\zig.zip"; throw 'wrong hash' }
if (Test-Path "$obj\zig_new") { Remove-Item -Recurse -Force "$obj\zig_new" }
Expand-Archive "$obj\zig.zip" "$obj\zig_new"
Move-Item (Get-ChildItem "$obj\zig_new" -Directory)[0].FullName "$obj\zig"
Remove-Item -Recurse "$obj\zig_new", "$obj\zig.zip"
