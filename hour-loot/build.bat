@echo off
rem Renders art\chest_styles.html to art\chest_styles.png with headless Edge (or Chrome).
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
set "OUT=%~dp0art\chest_styles.png"
if exist "%OUT%" del "%OUT%"
"%BROWSER%" --headless=new --disable-gpu --hide-scrollbars --no-first-run --user-data-dir="%TEMP%\hourloot_shot" --window-size=1600,1820 --virtual-time-budget=3000 --screenshot="%OUT%" "file:///%~dp0art/chest_styles.html"
if not exist "%OUT%" (
  echo Screenshot failed.
  exit /b 1
)
echo BUILD OK
