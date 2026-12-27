@echo off
rem Builds skiibal.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem Vendored Vulkan headers (taken from ..\murk once if this folder was started without them)
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders\vulkan\vulkan_core.h xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
rem The jungle music engine (jungle.h, leads.h) and its base.h come from ..\hangtown once, then live here
for %%f in (base.h jungle.h leads.h) do if not exist src\%%f if exist ..\hangtown\src\%%f copy /y ..\hangtown\src\%%f src\%%f >nul
if not exist src\jungle.h (echo BUILD FAILED: src\jungle.h missing & exit /b 1)
rem UniverseBox, which computes the sky, came from ..\spak once: just its headers and the scene packing, that's all the game needs
if not exist universebox_src\src\config.cpp if exist ..\spak\universebox_src\src\config.cpp (
  xcopy /e /i /q /y ..\spak\universebox_src\include universebox_src\include >nul
  if not exist universebox_src\src mkdir universebox_src\src
  copy /y ..\spak\universebox_src\src\config.cpp universebox_src\src\config.cpp >nul
  copy /y ..\spak\universebox_src\README.md universebox_src\README.md >nul
)
if not exist universebox_src\src\config.cpp (echo BUILD FAILED: universebox_src missing & exit /b 1)
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
:compiler
if not exist src\spv\world.frag.inc (echo BUILD FAILED: no compiled shaders in src\spv and no Vulkan SDK glslc to make them & exit /b 1)
rem If the game is still running its exe is locked: a running exe can't be deleted but can be renamed, so move it aside into obj\
if not exist obj mkdir obj
for %%x in (skiibal.exe skiibal_prebuilt.exe) do (
  if exist %%x del %%x >nul 2>nul
  if exist %%x move /y %%x obj\%%~nx.old%RANDOM%.exe >nul 2>nul
)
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
if not exist obj mkdir obj
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /DNOMINMAX /Ivkheaders /Iuniversebox_src\include /Foobj\ /Feskiibal.exe src\main.cpp src\skybake.cpp src\ranges.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -mwindows -DNOMINMAX -Ivkheaders -Iuniversebox_src/include -o skiibal.exe src/main.cpp src/skybake.cpp src/ranges.cpp -lwinmm -lgdi32 -luser32
goto done
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
copy /y skiibal.exe skiibal_prebuilt.exe >nul || (echo BUILD FAILED: could not copy skiibal_prebuilt.exe & exit /b 1)
rem If feel.req exists, measure how the mountain rides (no window, a few seconds, its own log). Alongside the screenshots if both are wanted
if exist feel.log del feel.log
if exist feel.req (
  del feel.req
  if exist shots.req (start "" /b skiibal.exe --feel) else (start "" /wait skiibal.exe --feel)
)
rem If shots.req exists, play a short autopiloted run that saves screenshots into shots\ and a log, then remove the request
if exist shots.req (
  echo Taking screenshots
  if not exist shots mkdir shots
  start "" /wait skiibal.exe --shots
  del shots.req
  if exist skiibal.log type skiibal.log
)
rem sky.req: only the tour of the times of day (under a minute)
if exist sky.req (
  del sky.req
  if not exist shots mkdir shots
  start "" /wait skiibal.exe --sky
  if exist skiibal.log type skiibal.log
)
rem anim.req: only the poses - you in the air, on an edge, grabbing, reloading, and everyone else mid-move
if exist anim.req (
  del anim.req
  if not exist shots mkdir shots
  start "" /wait skiibal.exe --anim
  if exist skiibal.log type skiibal.log
)
rem fov.req: guns, hands, legs and skis through six fields of view, and every move as a strip of twelve frames
if exist fov.req (
  del fov.req
  if not exist shots mkdir shots
  start "" /wait skiibal.exe --anim --fov
  if exist skiibal.log type skiibal.log
)
rem rare.req: the rare enemies and the events - a report without a window, then their poses, then a tour of them in action
if exist rare.req (
  del rare.req
  if not exist shots mkdir shots
  start "" /wait /low skiibal.exe --feel --rare
  start "" /wait skiibal.exe --anim --rare
  if exist skiibal.log type skiibal.log
  start "" /wait skiibal.exe --sky --rare
  if exist skiibal.log type skiibal.log
)
rem foe.req: the big cast - a report without a window, then everybody's portrait from both sides, then each of them at work
if exist foe.req (
  if not exist shots mkdir shots
  findstr /c:"pics" foe.req >nul || start "" /wait /low skiibal.exe --feel --foe
  findstr /c:"report" foe.req >nul || start "" /wait skiibal.exe --anim --foe
  if exist skiibal.log type skiibal.log
  findstr /c:"report" foe.req >nul || start "" /wait skiibal.exe --sky --foe
  if exist skiibal.log type skiibal.log
  del foe.req
)
rem haz.req: the five mountains with their bridges, lakes, trains and rivals, recoil and gear - a report without a window, then pictures
if exist haz.req (
  del haz.req
  if not exist shots mkdir shots
  start "" /wait /low skiibal.exe --feel --haz
  start "" /wait skiibal.exe --sky --haz
  if exist skiibal.log type skiibal.log
)
rem menu.req: the ski pass checked without a window, then a picture of every menu (well under a minute)
if exist menu.req (
  del menu.req
  if not exist shots mkdir shots
  start "" /wait /low skiibal.exe --feel --menu
  start "" /wait skiibal.exe --sky --haz --menu
  if exist skiibal.log type skiibal.log
)
rem war.req: half an hour of fighting for made-up players of different skill, no window: how many there are, when it kills you
if exist war.req (
  del war.req
  start "" /wait /low skiibal.exe --feel --war
)
if exist feel.log type feel.log
for %%f in (skiibal_prebuilt.exe) do echo BUILD OK (skiibal_prebuilt.exe %%~zf bytes)
exit /b 0
