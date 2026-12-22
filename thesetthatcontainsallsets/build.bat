@echo off
rem Compiles the generator with Visual C++ (or g++) and runs it. It writes every set, the previews and manifest.js.
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj
if exist obj\setgen.exe del obj\setgen.exe
where cl >nul 2>nul && goto msvc
set "VSI=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
if not exist "%VSI%\vswhere.exe" goto gcc
set "VS="
for /f "usebackq delims=" %%i in (`"%VSI%\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS goto gcc
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
where cl >nul 2>nul || goto gcc
:msvc
echo Building with Visual C++
cl /nologo /std:c++17 /O2 /fp:fast /MT /EHsc /W3 /wd4244 /wd4267 /wd4305 /wd4996 /wd4102 /D_CRT_SECURE_NO_WARNINGS /Foobj\ /Feobj\setgen.exe src\main.cpp /link user32.lib gdi32.lib ole32.lib windowscodecs.lib
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
goto run
:gcc
where g++ >nul 2>nul || (echo BUILD FAILED: no C++ compiler found. Install Visual Studio Build Tools or MinGW-w64 & exit /b 1)
echo Building with g++
g++ -std=c++17 -O2 -w -static -o obj\setgen.exe src\main.cpp -luser32 -lgdi32 -lole32 -luuid -lwindowscodecs || (echo BUILD FAILED & exit /b 1)
:run
rem developer shortcut: obj\only_tiles, obj\only_fonts or obj\only_audio regenerates just that kind
for %%k in (tiles fonts audio) do if exist obj\only_%%k (
  del obj\only_%%k
  obj\setgen.exe %%k
  echo PARTIAL RUN, %%k only
  exit /b 1
)
for %%c in (arcade nes snes n64 wii ps1 ps2 ps3 psx gameboy ds dreamcast) do if exist %%c rmdir /s /q %%c
obj\setgen.exe || (echo BUILD FAILED: the generator reported errors & exit /b 1)
rem developer check: obj\shot renders the catalog page with headless Edge
set "EDGE=%ProgramFiles(x86)%\Microsoft\Edge\Application\msedge.exe"
set "PAGE=%CD:\=/%"
if exist obj\shot if exist "%EDGE%" (
  start "" /b "%EDGE%" --headless=new --disable-gpu --user-data-dir="%CD%\obj\edge1" --window-size=1300,3900 --virtual-time-budget=6000 --screenshot="%CD%\obj\page_snes.png" "file:///%PAGE%/index.html#snes"
  "%EDGE%" --headless=new --disable-gpu --user-data-dir="%CD%\obj\edge2" --window-size=1300,3900 --virtual-time-budget=6000 --screenshot="%CD%\obj\page_ps3.png" "file:///%PAGE%/index.html#ps3"
  powershell -NoProfile -Command "for($i=0;$i -lt 40 -and -not((Test-Path obj\page_snes.png) -and (Test-Path obj\page_ps3.png));$i++){Start-Sleep -Milliseconds 500}"
)
echo BUILD OK
exit /b 0
