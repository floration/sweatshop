@echo off
rem Builds the Cocaine Diesel Explorer (cdexplorer\index.html) from the source in cocainediesel\.
where node >nul 2>nul
if errorlevel 1 (
  echo Node.js is not on the PATH.
  echo BUILD FAILED
  exit /b 1
)
rem Puts the comic together (the pictures come from Blender, see comic\README.txt).
node "%~dp0comic\tools\pages.js" || goto bad
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0comic\tools\print.ps1" || goto bad
if exist "%~dp0comic\obj\only" echo BUILD STOPPED EARLY, comic\obj\only is there& exit /b 0
rem Makes the Landlock patch for the game's server and checks that it compiles for Linux.
call "%~dp0cdlandlock\check.bat" || goto bad
if exist "%~dp0cdlandlock\obj\only" echo BUILD STOPPED EARLY, cdlandlock\obj\only is there& exit /b 0
rem Tests the bot's embed code and draws a preview of a status embed.
if not exist "%~dp0tools\embed\obj" mkdir "%~dp0tools\embed\obj"
node "%~dp0tools\embed\preview.js" "%~dp0..\..\embeds.js" "%~dp0tools\embed\status.md" "%~dp0tools\embed\obj\preview.html" || goto bad
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\embed\shot.ps1" || goto bad
rem Draws the map of a house in netscape-navigation's Epenstein3D.
node "%~dp0epenmap\map.js" || goto bad
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0epenmap\map.ps1" || goto bad
rem Tests the Cocaine Diesel master server and its patch for the game.
call "%~dp0cdmaster\check.bat" || goto bad
if not exist "%~dp0cdexplorer\obj" mkdir "%~dp0cdexplorer\obj"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\test_clean_quark.ps1" || goto bad
node "%~dp0cdexplorer\tools\origin.js" "%~dp0cdhistory" "%~dp0qfusion" "%~dp0cdexplorer" || goto bad
node "%~dp0cdexplorer\tools\origin_check.js" "%~dp0cdhistory" "%~dp0qfusion" "%~dp0cdexplorer" || goto bad
node --check "%~dp0cdexplorer\src\app.js" || goto bad
node "%~dp0cdexplorer\tools\renote.js" "%~dp0cdexplorer" || goto bad
node "%~dp0cdexplorer\tools\gen.js" "%~dp0cocainediesel" "%~dp0cdexplorer" || goto bad
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0cdexplorer\tools\check.ps1" || goto bad
echo BUILD OK
exit /b 0
:bad
echo BUILD FAILED
exit /b 1
