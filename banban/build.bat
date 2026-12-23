@echo off
rem Builds banban.exe (SOKOBANBAN) with whatever C++ compiler this PC has: Visual Studio or its Build Tools first, then g++.
rem With the Vulkan SDK installed the shaders are recompiled into src\spv first; otherwise the committed ones are used.
rem After building, the solver goes through every level (banban.exe --selftest). If one can't be solved, the build fails.
rem   gen.req    search for new levels instead (result in obj\gen.txt). Holds the seconds, and a chapter number if you want just one
rem   shots.req  also render screenshots into shots\, without a window
setlocal
cd /d "%~dp0"
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
if not exist obj mkdir obj
if not exist src\spv mkdir src\spv
if not exist assets mkdir assets
rem The art, fonts and sounds are the Dreamcast set of thesetthatcontainsallsets, copied here once
set "DC=..\thesetthatcontainsallsets\dreamcast"
set "SHEETS=01_turquoise-coast 02_graffiti-district 06_harbor-town-1986 12_music-planet 11_snow-resort 10_cosmic-station 13_casino-strip 15_zombie-estate 09_lost-pyramid 05_midnight-freeway 14_jungle-relic 07_ocean-trench 08_rocket-base"
rem A sheet that isn't here yet means the packed tiles are out of date
for %%f in (%SHEETS%) do if not exist assets\%%f.png if exist assets\tiles.bin del assets\tiles.bin
for %%f in (%SHEETS%) do if not exist assets\%%f.png copy /y "%DC%\tilesets\%%f.png" assets\ >nul
for %%f in (04_crazy-meter 15_rocket-skate 11_net-lobby) do if not exist assets\%%f.ttf copy /y "%DC%\fonts\%%f.ttf" assets\ >nul
for %%f in (02_ring-pickup 04_dash-release 05_homing-hit 07_can-shake 09_fare-bonus 10_heavy-kick 14_menu-whip 15_menu-decide 03_spin-charge) do if not exist assets\%%f.wav copy /y "%DC%\sfx\%%f.wav" assets\ >nul
for %%f in (01_hyper-lead 02_big-air-talkbox 03_funk-slap 04_ocean-pad 05_rave-piano 06_swirl-bell 07_sky-brass 08_disco-strings 11_house-kick 12_funky-snare 13_sixteenth-hat 14_bright-crash 16_agogo) do if not exist assets\i%%f.wav copy /y "%DC%\instruments\%%f.wav" assets\i%%f.wav >nul
set "PNGS="
setlocal enabledelayedexpansion
for %%f in (%SHEETS%) do set "PNGS=!PNGS! assets\%%f.png"
endlocal & set "PNGS=%PNGS%"
if exist gen.req goto compiler
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
:compiler
where cl >nul 2>nul && goto msvc
set "VSI=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
if not exist "%VSI%\vswhere.exe" goto gcc
set "VS="
for /f "usebackq delims=" %%i in (`"%VSI%\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS goto gcc
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
where cl >nul 2>nul || goto gcc
:msvc
set "CF=/nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /DNOMINMAX /Ivkheaders /Foobj\"
if exist gen.req goto genms
if not exist assets\tiles.bin (
  echo Packing the tiles
  cl %CF% /Feobj\pack.exe src\pack.cpp /link user32.lib gdi32.lib || goto done
  obj\pack.exe %PNGS% || goto packfail
)
echo Building with Visual C++
rc /nologo /i src /fo obj\assets.res src\assets.rc || goto done
cl %CF% /Febanban.exe src\main.cpp obj\assets.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
goto done
:genms
cl %CF% /Feobj\gen.exe src\gen.cpp || goto done
goto gen
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
if exist gen.req (
  g++ -std=c++17 -O2 -static -DNOMINMAX -o obj/gen.exe src/gen.cpp || goto done
  goto gen
)
if not exist assets\tiles.bin (
  g++ -std=c++17 -O2 -static -DNOMINMAX -o obj/pack.exe src/pack.cpp -lgdi32 -luser32 || goto done
  obj\pack.exe %PNGS% || goto packfail
)
windres -I src src/assets.rc -O coff -o obj/assets.o || goto done
g++ -std=c++17 -O2 -static -mwindows -DNOMINMAX -Ivkheaders -o banban.exe src/main.cpp obj/assets.o -lwinmm -lgdi32 -luser32
goto done
:gen
set /p SECS=<gen.req
obj\gen.exe %SECS% || (echo SEARCH FAILED & exit /b 1)
del gen.req
echo SEARCH DONE
exit /b 0
:packfail
echo BUILD FAILED: the tiles could not be packed
exit /b 1
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
if exist obj\selftest.txt del obj\selftest.txt
start "" /wait /low banban.exe --selftest
if errorlevel 1 (
  if exist obj\selftest.txt type obj\selftest.txt
  echo BUILD FAILED: a level did not pass
  exit /b 1
)
type obj\selftest.txt
if exist shots.req (
  start "" /wait /low banban.exe --shots
  if errorlevel 1 (type obj\shots.log & echo BUILD FAILED: the screenshots did not render & exit /b 1)
  del shots.req
  type obj\shots.log
)
copy /y banban.exe banban_prebuilt.exe >nul || (echo BUILD FAILED: could not copy banban_prebuilt.exe & exit /b 1)
for %%f in (banban_prebuilt.exe) do echo PREBUILT SIZE %%~zf
echo BUILD OK
exit /b 0
