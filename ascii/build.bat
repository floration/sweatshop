@echo off
rem Builds ascii.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem Khronos' Vulkan headers are vendored in vkheaders\ (first build copies them from ..\murk when missing)
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
rem The font (goochie's DePixelSchmal) is baked into the exe as the byte list src\font_main.inc
if not exist assets mkdir assets
if exist assets\determination.ttf del /q assets\determination.ttf
if exist src\font_determination.inc del /q src\font_determination.inc
if exist src\font_pixel.inc del /q src\font_pixel.inc
if exist assets\PublicPixel.ttf del /q assets\PublicPixel.ttf
if exist src\font_hud.inc del /q src\font_hud.inc
if exist assets\8-bit-hud.ttf del /q assets\8-bit-hud.ttf
if not exist assets\DePixelSchmal.ttf if exist uploads\DePixelSchmal.ttf copy /y uploads\DePixelSchmal.ttf assets\DePixelSchmal.ttf >nul
if exist assets\DePixelSchmal.ttf if not exist src\font_main.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\DePixelSchmal.ttf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_main.inc', $s.ToString())"
if not exist src\font_main.inc echo 0, > src\font_main.inc
rem goochie's Alkhemikal: a second font for big buttons (the start button), baked the same way into src\font_alk.inc
if not exist assets\Alkhemikal.ttf if exist uploads\Alkhemikal.ttf copy /y uploads\Alkhemikal.ttf assets\Alkhemikal.ttf >nul
if exist assets\Alkhemikal.ttf if not exist src\font_alk.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\Alkhemikal.ttf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_alk.inc', $s.ToString())"
if not exist src\font_alk.inc echo 0, > src\font_alk.inc
rem the hand-made world: goochie's world.txt from the world editor (uploads\world.txt -> assets\world.txt), baked into src\world_data.inc
if exist uploads\world.txt copy /y uploads\world.txt assets\world.txt >nul
if exist assets\world.txt powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\world.txt'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\world_data.inc', $s.ToString())"
if not exist assets\world.txt echo 0, > src\world_data.inc
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.0 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
:compiler
if not exist src\spv\blit.vert.inc (echo BUILD FAILED: src\spv is missing and no glslc was found & exit /b 1)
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
rem frame art: the 1-bit frame sheets are baked into src\frames.inc by tools\bake.cpp
if not exist assets\frames_1-bit.png if exist uploads\frames_1-bit.png copy /y uploads\frames_1-bit.png assets\frames_1-bit.png >nul
if not exist assets\frames-32-4.png if exist uploads\frames-32-4.png copy /y uploads\frames-32-4.png assets\frames-32-4.png >nul
if not exist assets\icons-general.png if exist uploads\general.png copy /y uploads\general.png assets\icons-general.png >nul & set "NEEDBAKE=1"
if not exist assets\iso.png if exist uploads\tileset_isometric_pack_1bit_white.png copy /y uploads\tileset_isometric_pack_1bit_white.png assets\iso.png >nul & set "NEEDBAKE=1"
if not exist assets\creatures3.png if exist uploads\creatures_transparent.png copy /y uploads\creatures_transparent.png assets\creatures3.png >nul & set "NEEDBAKE=1"
if not exist assets\patterns.png if exist "uploads\1bit_16px_patterns_and_tiles_-_outlines.png" copy /y "uploads\1bit_16px_patterns_and_tiles_-_outlines.png" assets\patterns.png >nul & set "NEEDBAKE=1"
if not exist assets\monsters2.png if exist uploads\sheet.png copy /y uploads\sheet.png assets\monsters2.png >nul & set "NEEDBAKE=1"
if not exist assets\guignol.png if exist uploads\Guignol.png copy /y uploads\Guignol.png assets\guignol.png >nul & set "NEEDBAKE=1"
if not exist assets\pcb.png if exist uploads\Heti_PCB_RPG_1bitAssetPack.png copy /y uploads\Heti_PCB_RPG_1bitAssetPack.png assets\pcb.png >nul & set "NEEDBAKE=1"
if not exist assets\frames-more.png if exist uploads\image.png copy /y uploads\image.png assets\frames-more.png >nul & set "NEEDBAKE=1"
rem goochie's plants & rocks sheet (uploaded as image.png after frames-more was taken from an earlier image.png)
if not exist assets\plants.png if exist uploads\image.png copy /y uploads\image.png assets\plants.png >nul
rem goochie's player model (the next image.png upload)
if not exist assets\player.png if exist uploads\image.png copy /y uploads\image.png assets\player.png >nul & set "NEEDBAKE=1"
set "NEEDBAKE="
if not exist src\frames.inc set "NEEDBAKE=1"
if not exist src\icons.inc set "NEEDBAKE=1"
if not exist src\sprites.inc set "NEEDBAKE=1"
if not exist src\iso.inc set "NEEDBAKE=1"
if not exist src\patterns.inc set "NEEDBAKE=1"
if not exist src\fxpats.inc set "NEEDBAKE=1"
if not exist src\art32.inc set "NEEDBAKE=1"
if not exist src\plants.inc set "NEEDBAKE=1"
if not exist src\player.inc set "NEEDBAKE=1"
if not exist assets\fx mkdir assets\fx
if not exist assets\items if exist uploads\items.zip powershell -NoProfile -Command "Expand-Archive -Force -LiteralPath 'uploads\items.zip' -DestinationPath 'assets\items'"
for %%f in (241inter0n 242inter1n 243inter2n 202thread0n 203blo0n 204swi0n 205whtvr0n 211circlepart0n 212circlepart1n 213circlepartwave0n) do if not exist assets\fx\%%f.png if exist uploads\%%f.png copy /y uploads\%%f.png assets\fx\%%f.png >nul & set "NEEDBAKE=1"
if exist src\tiles8.inc del src\tiles8.inc
if exist test_results\tiles_p1.png del test_results\tiles_p*.png
if exist obj\rebake set "NEEDBAKE=1"
if exist obj\inspect set "NEEDBAKE=1"
if defined NEEDBAKE (
  cl /nologo /std:c++17 /O2 /EHsc /W3 /wd4244 /wd4267 /wd4996 /Foobj\ /Feobj\bake.exe tools\bake.cpp >obj\bake_build.txt || (type obj\bake_build.txt & echo BUILD FAILED: frame baker did not compile & exit /b 1)
  if exist obj\inspect obj\bake.exe --inspect
  obj\bake.exe || (echo BUILD FAILED: frame bake failed & exit /b 1)
)
rem the old exe goes first, so a failed compile can never leave a stale one to be copied as the prebuilt
if exist ascii.exe del /q ascii.exe
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Isrc /Foobj\ /Feascii.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib || (echo BUILD FAILED & exit /b 1)
if not exist ascii.exe (echo BUILD FAILED: no ascii.exe & exit /b 1)
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
if exist ascii.exe del /q ascii.exe
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -Isrc -o ascii.exe src/main.cpp -lwinmm -lgdi32 -luser32 || (echo BUILD FAILED & exit /b 1)
if not exist ascii.exe (echo BUILD FAILED: no ascii.exe & exit /b 1)
goto done
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
copy /y ascii.exe ascii_prebuilt.exe >nul || (echo BUILD FAILED: could not copy ascii_prebuilt.exe & exit /b 1)
rem Developer smoke test: only runs when obj\autotest exists (obj\ is never committed). Renders a few shots into test_results\.
if exist obj\autotest (
  if not exist test_results mkdir test_results
  start /wait "" ascii.exe --shots
  type test_results\log.txt
)
echo BUILD OK
exit /b 0
