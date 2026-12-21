@echo off
rem Sets Claude Code's default model to "opus" (the newest Opus your Claude Code knows).
rem Backs up settings.json to settings.json.bak first. Restart the bot afterwards.
powershell -NoProfile -ExecutionPolicy Bypass -Command ^
  "$p = Join-Path $env:USERPROFILE '.claude\settings.json';" ^
  "if (Test-Path $p) { Copy-Item $p ($p + '.bak') -Force; $j = Get-Content $p -Raw | ConvertFrom-Json } else { $j = New-Object PSObject };" ^
  "$j | Add-Member -NotePropertyName model -NotePropertyValue 'opus' -Force;" ^
  "$j | ConvertTo-Json -Depth 20 | Set-Content $p -Encoding UTF8;" ^
  "Write-Host ('model set to opus in ' + $p)"
echo.
echo Now restart the bot. If it still says 5.5, run: claude update
pause
