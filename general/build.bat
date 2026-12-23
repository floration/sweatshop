@echo off
rem Builds the Cocaine Diesel Explorer (cdexplorer\index.html) from the source in cocainediesel\.
where node >nul 2>nul
if errorlevel 1 (
  echo Node.js is not on the PATH.
  echo BUILD FAILED
  exit /b 1
)
if not exist "%~dp0cdexplorer\obj" mkdir "%~dp0cdexplorer\obj"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\test_clean_quark.ps1" || goto bad
node "%~dp0cdexplorer\tools\origin.js" "%~dp0cdhistory" "%~dp0qfusion" "%~dp0cdexplorer" || goto bad
node "%~dp0cdexplorer\tools\origin_check.js" "%~dp0cdhistory" "%~dp0qfusion" "%~dp0cdexplorer" || goto bad
node --check "%~dp0cdexplorer\src\app.js" || goto bad
node "%~dp0cdexplorer\tools\gen.js" "%~dp0cocainediesel" "%~dp0cdexplorer" || goto bad
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0cdexplorer\tools\check.ps1" || goto bad
echo BUILD OK
exit /b 0
:bad
echo BUILD FAILED
exit /b 1
