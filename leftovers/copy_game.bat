@echo off
set "S=C:\Users\user\Documents\Codex\2026-12-21\new-chat-3\cocainediesel"
set "D=C:\Users\user\Desktop\Goochie\sweatshop\leftovers\cocainediesel"
set "BAD="

if not exist "%S%\client.exe" (
  echo Could not find the game in %S%
  pause
  exit /b 1
)

robocopy "%S%\base" "%D%\base" /E /XF "%S%\base\config.cfg" /NFL /NDL /NJH /NP
if errorlevel 8 set BAD=1
robocopy "%S%\source" "%D%\source" /E /NFL /NDL /NJH /NP
if errorlevel 8 set BAD=1
robocopy "%S%\tools" "%D%\tools" /E /NFL /NDL /NJH /NP
if errorlevel 8 set BAD=1
robocopy "%S%" "%D%" client.exe server.exe dieselmap.exe arena_import.exe make.lua build.bat README.md /NFL /NDL /NJH /NP
if errorlevel 8 set BAD=1

echo.
if defined BAD (echo SOMETHING FAILED - send a screenshot of this window) else (echo COPY OK - say "done" in Discord)
pause
