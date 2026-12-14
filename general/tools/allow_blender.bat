<# : batch part (PowerShell sees this as a comment)
@echo off
powershell -NoProfile -ExecutionPolicy Bypass -Command "iex (Get-Content -Raw -LiteralPath '%~f0')"
pause
exit /b
#>

# ---- PowerShell part ----
# Lets the sweatshop Claude bot run Blender:
#  1. finds blender.exe
#  2. adds its folder to your user PATH (so the bot can just call "blender")
#  3. adds allow rules + the Blender folder to %USERPROFILE%\.claude\settings.json (backup saved as .bak)

$ErrorActionPreference = 'Stop'

$exe = $null
$onPath = Get-Command blender.exe -ErrorAction SilentlyContinue
if ($onPath) { $exe = $onPath.Source }
if (-not $exe) {
    $roots = @("$env:ProgramFiles\Blender Foundation",
               "${env:ProgramFiles(x86)}\Steam\steamapps\common\Blender",
               "$env:ProgramFiles\Steam\steamapps\common\Blender",
               "$env:LOCALAPPDATA\Programs") | Where-Object { Test-Path $_ }
    $hit = $null
    if ($roots) { $hit = Get-ChildItem $roots -Recurse -Depth 3 -Filter blender.exe -ErrorAction SilentlyContinue |
           Sort-Object LastWriteTime -Descending | Select-Object -First 1 }
    if ($hit) { $exe = $hit.FullName }
}
if (-not $exe) {
    $exe = (Read-Host "Couldn't find blender.exe. Paste its full path").Trim('"')
}
if (-not (Test-Path $exe)) { Write-Host "Not found: $exe" -ForegroundColor Red; return }
$dir = Split-Path $exe
Write-Host "Blender: $exe" -ForegroundColor Green

# 1) user PATH
$userPath = [Environment]::GetEnvironmentVariable('Path', 'User')
if (-not $userPath) { $userPath = '' }
if (($userPath -split ';') -notcontains $dir) {
    [Environment]::SetEnvironmentVariable('Path', ($userPath.TrimEnd(';') + ';' + $dir).TrimStart(';'), 'User')
    Write-Host "Added to user PATH: $dir"
} else { Write-Host "Already on user PATH." }

# 2) Claude settings
$cdir = Join-Path $env:USERPROFILE '.claude'
if (-not (Test-Path $cdir)) { New-Item -ItemType Directory $cdir | Out-Null }
$f = Join-Path $cdir 'settings.json'
if (Test-Path $f) {
    Copy-Item $f "$f.bak" -Force
    $raw = Get-Content -Raw $f
    if ($raw.Trim()) { $s = $raw | ConvertFrom-Json } else { $s = New-Object psobject }
} else { $s = New-Object psobject }

function Set-Prop($o, $n, $v) {
    if ($o.PSObject.Properties[$n]) { $o.$n = $v } else { $o | Add-Member -NotePropertyName $n -NotePropertyValue $v }
}
if (-not $s.PSObject.Properties['permissions']) { Set-Prop $s 'permissions' (New-Object psobject) }
$p = $s.permissions

$allow = @(); if ($p.PSObject.Properties['allow']) { $allow = @($p.allow) }
foreach ($r in 'Bash(blender:*)', 'Bash(blender.exe:*)', 'PowerShell(blender:*)', 'PowerShell(blender.exe:*)') {
    if ($allow -notcontains $r) { $allow += $r }
}
Set-Prop $p 'allow' ([object[]]$allow)

$dirs = @(); if ($p.PSObject.Properties['additionalDirectories']) { $dirs = @($p.additionalDirectories) }
$fwd = $dir -replace '\\', '/'
if ($dirs -notcontains $fwd) { $dirs += $fwd }
Set-Prop $p 'additionalDirectories' ([object[]]$dirs)

$json = $s | ConvertTo-Json -Depth 20
[IO.File]::WriteAllText($f, $json, (New-Object Text.UTF8Encoding $false))
Write-Host "Updated $f (backup: settings.json.bak)" -ForegroundColor Green
Write-Host ""
Write-Host "Restart the Discord bot so it picks up the new PATH." -ForegroundColor Yellow
