@echo off
rem Builds rts.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
rem goochie's tile packs arrive as .rar in uploads\; Windows' own tar (libarchive) unpacks them into packs\
if exist uploads if not exist packs mkdir packs
if exist uploads for %%f in (uploads\*.rar) do if not exist "packs\%%~nf\.done" (
  if not exist "packs\%%~nf" mkdir "packs\%%~nf"
  "%SystemRoot%\System32\tar.exe" -xf "%%f" -C "packs\%%~nf" && echo.> "packs\%%~nf\.done"
)
rem The tiles the game uses are copied out of the packs into assets\ (committed) under short names.
if not exist assets mkdir assets
set "OW=packs\SBS_-_Isometric_Overworld_Pack_-_Small\Overworld - Small\Flat"
set "SS=packs\SBS_-_Isometric_Stone_Soup\Tile-Sets"
set "CR=packs\SBS_-_Isometric_Crates_Pack_-_64x64\Small 64x64\Wood"
if not exist assets\ow_terrain1.png copy /y "%OW%\Overworld - Terrain 1 - Flat 128x64.png" assets\ow_terrain1.png >nul
if not exist assets\ow_terrain1.tsx copy /y "%OW%\Tiled Tsx\Overworld - Terrain 1 - Flat 128x64.tsx" assets\ow_terrain1.tsx >nul
if not exist assets\ow_terrain2.png copy /y "%OW%\Overworld - Terrain 2 - Flat 128x64.png" assets\ow_terrain2.png >nul
if not exist assets\ow_terrain2.tsx copy /y "%OW%\Tiled Tsx\Overworld - Terrain 2 - Flat 128x64.tsx" assets\ow_terrain2.tsx >nul
if not exist assets\ow_terrain3.png copy /y "%OW%\Overworld - Terrain 3 - Flat 128x64.png" assets\ow_terrain3.png >nul
if not exist assets\ow_terrain3.tsx copy /y "%OW%\Tiled Tsx\Overworld - Terrain 3 - Flat 128x64.tsx" assets\ow_terrain3.tsx >nul
if not exist assets\ow_forest.png copy /y "%OW%\Overworld - Forest - Flat 128x64.png" assets\ow_forest.png >nul
if not exist assets\ow_forest.tsx copy /y "%OW%\Tiled Tsx\Overworld - Forest - Flat 128x64.tsx" assets\ow_forest.tsx >nul
if not exist assets\ow_water.png copy /y "%OW%\Overworld - Water - Flat 128x64.png" assets\ow_water.png >nul
if not exist assets\ow_water.tsx copy /y "%OW%\Tiled Tsx\Overworld - Water - Flat 128x64.tsx" assets\ow_water.tsx >nul
if not exist assets\iss_brick.png copy /y "%SS%\Walls\Block\ISS_Block_Stone_Brick-64x64.png" assets\iss_brick.png >nul
if not exist assets\iss_brick.tsx copy /y "%SS%\Tsx\ISS_Block_Stone_Brick-64x64.tsx" assets\iss_brick.tsx >nul
if not exist assets\iss_stone.png copy /y "%SS%\Walls\Block\ISS_Block_Stone_1-64x64.png" assets\iss_stone.png >nul
if not exist assets\iss_stone.tsx copy /y "%SS%\Tsx\ISS_Block_Stone_1-64x64.tsx" assets\iss_stone.tsx >nul
if not exist assets\crates_wood.png copy /y "%CR%\Crates-Wood_01-L-64x64.png" assets\crates_wood.png >nul
if not exist assets\crates_wood.tsx copy /y "%CR%\Tiled Tsx\Crates-Wood_01-L-64x64.tsx" assets\crates_wood.tsx >nul
if not exist assets\determination.ttf copy /y ..\mindfuck-sp\assets\determination.ttf assets\determination.ttf >nul
for %%f in (ow_terrain1 ow_terrain2 ow_terrain3 ow_forest ow_water iss_brick iss_stone crates_wood) do (
  if not exist assets\%%f.png (echo BUILD FAILED: missing assets\%%f.png & exit /b 1)
  if not exist assets\%%f.tsx (echo BUILD FAILED: missing assets\%%f.tsx & exit /b 1)
)
if not exist assets\determination.ttf (echo BUILD FAILED: missing assets\determination.ttf & exit /b 1)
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
if not exist src\spv\sprite.frag.inc (echo BUILD FAILED: no compiled shaders and no glslc & exit /b 1)
rem A running game locks its exe; Windows still lets a running exe be renamed, so move locked ones aside.
del /q rts_old*.exe >nul 2>nul
if exist rts.exe del /q rts.exe >nul 2>nul
if exist rts.exe ren rts.exe rts_old%RANDOM%.exe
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
rc /nologo /fo obj\rts.res src\rts.rc || (echo BUILD FAILED: resource compile & exit /b 1)
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Ferts.exe src\main.cpp obj\rts.res /link /SUBSYSTEM:WINDOWS /STACK:8388608 user32.lib gdi32.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
if not exist obj mkdir obj
windres src/rts.rc -O coff -o obj/rts_res.o || (echo BUILD FAILED: resource compile & exit /b 1)
g++ -std=c++17 -O2 -static -mwindows -Wl,--stack,8388608 -Ivkheaders -o rts.exe src/main.cpp obj/rts_res.o -lwinmm -lgdi32 -luser32
goto done

:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
if exist rts_prebuilt.exe del /q rts_prebuilt.exe >nul 2>nul
if exist rts_prebuilt.exe ren rts_prebuilt.exe rts_oldpre%RANDOM%.exe
copy /y rts.exe rts_prebuilt.exe >nul || (echo BUILD FAILED: could not copy rts_prebuilt.exe & exit /b 1)
rem Developer smoke test: only runs when obj\autotest exists (obj\ is never committed). Writes test_results\.
if exist obj\autotest (
  .\rts.exe --shots
  type test_results\log.txt
)
echo BUILD OK
exit /b 0
