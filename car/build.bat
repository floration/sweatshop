@echo off
rem Builds car.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem Vendored Vulkan headers (taken from ..\murk once if this folder was started without them)
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders\vulkan\vulkan_core.h xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
rem Source assets: the car model + texture (uploads\ is not committed, assets\ is)
if not exist assets mkdir assets
if not exist assets\Car04.fbx if exist uploads\Car04.fbx copy /y uploads\Car04.fbx assets\Car04.fbx >nul
if not exist assets\tex_carTexture.png if exist uploads\tex_carTexture.png copy /y uploads\tex_carTexture.png assets\tex_carTexture.png >nul
rem The car mesh + texture are baked into src\car_model.inc by tools\export_car.py (needs Blender; the .inc is committed)
if not exist src\car_model.inc (
  where blender >nul 2>nul || (echo BUILD FAILED: src\car_model.inc missing and Blender not found & exit /b 1)
  blender -b -P tools\export_car.py -- assets\Car04.fbx assets\tex_carTexture.png src\car_model.inc >nul || (echo BUILD FAILED: car export & exit /b 1)
)
rem The HUD font (Determination) is baked into the exe as the byte list src\font_determination.inc
if not exist assets\determination.ttf if exist ..\mindfuck-sp\assets\determination.ttf copy /y ..\mindfuck-sp\assets\determination.ttf assets\determination.ttf >nul
if exist assets\determination.ttf if not exist src\font_determination.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\determination.ttf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_determination.inc', $s.ToString())"
if not exist src\font_determination.inc echo 0, > src\font_determination.inc
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto noglslc
echo Compiling shaders
if not exist src\spv mkdir src\spv
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
goto compiler
:noglslc
if not exist src\spv\world.frag.inc (echo BUILD FAILED: no glslc and no precompiled shaders in src\spv & exit /b 1)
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
echo Building with Visual C++
if not exist obj mkdir obj
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Fecar.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o car.exe src/main.cpp -lgdi32 -luser32 -lwinmm
goto done
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
copy /y car.exe car_prebuilt.exe >nul || (echo BUILD FAILED: could not copy car_prebuilt.exe & exit /b 1)
rem Developer smoke test: only runs when obj\autotest exists (obj\ is never committed). Drives a scripted
rem launch / drift / grip corner offscreen (no window) and writes screenshots + telemetry into test_results\.
if exist obj\autotest (
  if not exist test_results mkdir test_results
  start "" /wait car.exe --shots
  type test_results\log.txt
)
echo BUILD OK
exit /b 0
