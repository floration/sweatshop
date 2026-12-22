@echo off
rem Compiles the generator and the editor with Visual C++ (or g++), runs the generator to write every set,
rem tests the editor off screen, and copies it to thesetthatcontainsallsets_prebuilt.exe.
setlocal
cd /d "%~dp0"
set "NAME=thesetthatcontainsallsets"
if not exist obj mkdir obj
if exist obj\setgen.exe del obj\setgen.exe
if exist %NAME%.exe del %NAME%.exe
if exist %NAME%.exe (echo BUILD FAILED: close the editor first & exit /b 1)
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
set "CF=/nologo /std:c++17 /O2 /fp:fast /MT /EHsc /W3 /wd4244 /wd4267 /wd4305 /wd4996 /wd4102 /D_CRT_SECURE_NO_WARNINGS /Foobj\"
cl %CF% /c /MP src\main.cpp src\editor.cpp
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
link /nologo /OUT:obj\setgen.exe /MAP:obj\setgen.map obj\main.obj user32.lib gdi32.lib ole32.lib windowscodecs.lib
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
link /nologo /OUT:%NAME%.exe /SUBSYSTEM:WINDOWS /MAP:obj\editor.map obj\editor.obj user32.lib gdi32.lib ole32.lib windowscodecs.lib winmm.lib comdlg32.lib shell32.lib
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
goto run
:gcc
where g++ >nul 2>nul || (echo BUILD FAILED: no C++ compiler found. Install Visual Studio Build Tools or MinGW-w64 & exit /b 1)
echo Building with g++
g++ -std=c++17 -O2 -w -static -o obj\setgen.exe src\main.cpp -luser32 -lgdi32 -lole32 -luuid -lwindowscodecs || (echo BUILD FAILED & exit /b 1)
g++ -std=c++17 -O2 -w -static -mwindows -o %NAME%.exe src\editor.cpp -luser32 -lgdi32 -lole32 -luuid -lwindowscodecs -lwinmm -lcomdlg32 -lshell32 || (echo BUILD FAILED & exit /b 1)
:run
rem developer shortcuts: obj\only_tiles, only_fonts or only_audio regenerates just that kind, only_editor skips generating
for %%k in (tiles fonts audio) do if exist obj\only_%%k (
  del obj\only_%%k
  obj\setgen.exe %%k
  echo PARTIAL RUN, %%k only
  exit /b 1
)
rem obj\soak draws every tileset three times over, to catch crashes that only happen now and then
if exist obj\soak (
  del obj\soak
  for %%n in (1 2 3) do obj\setgen.exe tiles | findstr /i "crash memory tilesets.*s$ errors ERROR:"
  exit /b 1
)
if exist obj\only_editor (
  del obj\only_editor
  echo Skipping the generator
  goto editor
)
for %%c in (arcade nes snes n64 wii ps1 ps2 ps3 psx gameboy ds dreamcast atari2600 mastersystem genesis gba virtualboy saturn gamecube xbox ps4 xboxone switch ps5 xboxseries switch2 pc_cga pc_ega pc_vga pc_dos3d pc_win98 pc_gaming) do if exist %%c rmdir /s /q %%c
obj\setgen.exe
set "GE=%errorlevel%"
if not "%GE%"=="0" (echo BUILD FAILED: the generator reported errors, code %GE% & exit /b 1)
:editor
echo Testing the editor
rem nine test processes run side by side, each needs at most about half a minute
if exist obj\edtest rmdir /s /q obj\edtest
if exist obj\edtest.log del obj\edtest.log
start "" /wait %NAME%.exe --test
set "TE=%errorlevel%"
if exist obj\edtest.log type obj\edtest.log
if not "%TE%"=="0" (echo BUILD FAILED: editor tests returned %TE% & exit /b 1)
rem developer check: obj\shot renders the catalog page with headless Edge
set "EDGE=%ProgramFiles(x86)%\Microsoft\Edge\Application\msedge.exe"
set "PAGE=%CD:\=/%"
if exist obj\shot if exist "%EDGE%" (
  del obj\shot
  start "" /b "%EDGE%" --headless=new --disable-gpu --user-data-dir="%CD%\obj\edge1" --window-size=1300,3900 --virtual-time-budget=6000 --screenshot="%CD%\obj\page_snes.png" "file:///%PAGE%/index.html#snes"
  "%EDGE%" --headless=new --disable-gpu --user-data-dir="%CD%\obj\edge2" --window-size=1300,3900 --virtual-time-budget=6000 --screenshot="%CD%\obj\page_ps3.png" "file:///%PAGE%/index.html#ps3"
  powershell -NoProfile -Command "for($i=0;$i -lt 40 -and -not((Test-Path obj\page_snes.png) -and (Test-Path obj\page_ps3.png));$i++){Start-Sleep -Milliseconds 500}"
)
if exist previews copy /y obj\ed_snes_tiles_scene.png previews\editor_level.png >nul
if exist previews copy /y obj\ed_snes_tiles_paint.png previews\editor_paint.png >nul
if exist previews copy /y obj\ed_snes_palettes_edit.png previews\editor_palette.png >nul
if exist previews copy /y obj\ed_snes_inst_edit.png previews\editor_instrument.png >nul
copy /y %NAME%.exe %NAME%_prebuilt.exe >nul || (echo BUILD FAILED: could not copy the prebuilt exe & exit /b 1)
echo BUILD OK
exit /b 0
