@echo off
rem Renders the art\*.html style sheets to PNGs with headless Edge (or Chrome).
setlocal
cd /d "%~dp0"
set "E1=%ProgramFiles(x86)%\Microsoft\Edge\Application\msedge.exe"
set "E2=%ProgramFiles%\Microsoft\Edge\Application\msedge.exe"
set "E3=%ProgramFiles%\Google\Chrome\Application\chrome.exe"
set "E4=%LocalAppData%\Google\Chrome\Application\chrome.exe"
set "BROWSER="
if exist "%E1%" set "BROWSER=%E1%"
if not defined BROWSER if exist "%E2%" set "BROWSER=%E2%"
if not defined BROWSER if exist "%E3%" set "BROWSER=%E3%"
if not defined BROWSER if exist "%E4%" set "BROWSER=%E4%"
if not defined BROWSER (
  echo No Edge or Chrome found.
  exit /b 1
)
call :shot chest_styles 1600 1820 || exit /b 1
call :shot console_styles 1600 1420 || exit /b 1
echo BUILD OK
exit /b 0

:shot
set "OUT=%~dp0art\%1.png"
if exist "%OUT%" del "%OUT%"
"%BROWSER%" --headless=new --disable-gpu --hide-scrollbars --no-first-run --user-data-dir="%TEMP%\hourloot_shot" --window-size=%2,%3 --virtual-time-budget=3000 --screenshot="%OUT%" "file:///%~dp0art/%1.html"
if not exist "%OUT%" (
  echo Screenshot of %1 failed.
  exit /b 1
)
exit /b 0
