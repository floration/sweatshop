@echo off
rem Builds warr.exe with whatever C++ compiler this PC has: Visual Studio (or its Build Tools) first, then g++.
rem Recompiles shaders\ into src\spv\ when the Vulkan SDK is installed (otherwise the committed SPIR-V headers are used).
rem Optional: obj\selftest.flag runs every era and history battle headless; obj\shots.txt lists screenshot runs.
setlocal
cd /d "%~dp0"
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\krang\vkheaders xcopy /e /i /q ..\krang\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\hangtown\vkheaders xcopy /e /i /q ..\hangtown\vkheaders vkheaders >nul
if not exist obj mkdir obj
if not exist src\spv mkdir src\spv

set "GLSLV="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslangValidator.exe" set "GLSLV=%VULKAN_SDK%\Bin\glslangValidator.exe"
if not defined GLSLV for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslangValidator.exe" set "GLSLV=%%d\Bin\glslangValidator.exe"
if defined GLSLV (
  echo Compiling shaders
  "%GLSLV%" -V --target-env vulkan1.3 --quiet --vn spv_world_vert -o src\spv\world_vert.h shaders\world.vert || (echo BUILD FAILED: shader & exit /b 1)
  "%GLSLV%" -V --target-env vulkan1.3 --quiet --vn spv_world_frag -o src\spv\world_frag.h shaders\world.frag || (echo BUILD FAILED: shader & exit /b 1)
)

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
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /wd4018 /wd4838 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Fewarr.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib shell32.lib ws2_32.lib iphlpapi.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o warr.exe src/main.cpp -lwinmm -lgdi32 -luser32 -lshell32 -lws2_32 -liphlpapi
goto done
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
if exist obj\selftest.flag (
  echo Running self test
  "%~dp0warr.exe" --selftest
  type warr_selftest.txt
)
if exist obj\shots.txt (
  for /f "usebackq delims=" %%a in ("obj\shots.txt") do start "" /wait "%~dp0warr.exe" %%a
)
copy /y warr.exe warr_prebuilt.exe >nul || (echo BUILD FAILED: could not copy warr_prebuilt.exe & exit /b 1)
echo BUILD OK
exit /b 0
