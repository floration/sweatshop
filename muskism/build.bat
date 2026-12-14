@echo off
rem Builds muskism.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK is installed, shaders\ are recompiled into src\spv\*.h first; otherwise the committed SPIR-V headers are used.
setlocal
cd /d "%~dp0"
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
set "GLSL="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslangValidator.exe" set "GLSL=%VULKAN_SDK%\Bin\glslangValidator.exe"
if not defined GLSL for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslangValidator.exe" set "GLSL=%%d\Bin\glslangValidator.exe"
if not defined GLSL goto noglsl
if not exist src\spv mkdir src\spv
call :shader tri_vert tri.vert || goto shaderfail
call :shader tri_frag tri.frag || goto shaderfail
call :shader sky_vert sky.vert || goto shaderfail
call :shader sky_frag sky.frag || goto shaderfail
call :shader down_frag down.frag || goto shaderfail
call :shader blur_frag blur.frag || goto shaderfail
call :shader comp_frag comp.frag || goto shaderfail
echo Shaders compiled
goto compile
:noglsl
echo glslangValidator not found, using the SPIR-V already in src\spv
:compile
where cl >nul 2>nul && goto msvc
set "VSI=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
if not exist "%VSI%\vswhere.exe" goto gcc
set "VS="
pushd "%VSI%"
for /f "usebackq delims=" %%i in (`.\vswhere.exe -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
popd
if not defined VS goto gcc
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
where cl >nul 2>nul || goto gcc
:msvc
echo Building with Visual C++
if not exist obj mkdir obj
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Isrc /Foobj\ /Femuskism.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -Isrc -o muskism.exe src/main.cpp -lwinmm -lgdi32 -luser32
goto done
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
copy /y muskism.exe muskism_prebuilt.exe >nul || (echo BUILD FAILED: could not copy muskism_prebuilt.exe & exit /b 1)
echo BUILD OK
exit /b 0

:shaderfail
echo BUILD FAILED: shader compile error
exit /b 1

:shader
"%GLSL%" -V --target-env vulkan1.3 --vn spv_%1 -o src\spv\%1.h shaders\%2 >nul
if errorlevel 1 (
  "%GLSL%" -V --target-env vulkan1.3 -o "%TEMP%\muskism_%1.spv" shaders\%2
  exit /b 1
)
exit /b 0
