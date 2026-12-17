@echo off
rem Builds pinny.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem The vendored Vulkan headers come from a sibling project the first time (they are committed afterwards).
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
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
if not exist src\spv\world.frag.inc (echo BUILD FAILED: no glslc and no committed src\spv & exit /b 1)
rem A running game locks its exe; Windows still lets a running exe be renamed, so move locked ones aside.
del /q pinny_old*.exe >nul 2>nul
if exist pinny.exe del /q pinny.exe >nul 2>nul
if exist pinny.exe ren pinny.exe pinny_old%RANDOM%.exe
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
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Fepinny.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o pinny.exe src/main.cpp -lwinmm -lgdi32 -luser32
goto done
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
if exist pinny_prebuilt.exe del /q pinny_prebuilt.exe >nul 2>nul
if exist pinny_prebuilt.exe ren pinny_prebuilt.exe pinny_oldpre%RANDOM%.exe
copy /y pinny.exe pinny_prebuilt.exe >nul || (echo BUILD FAILED: could not copy pinny_prebuilt.exe & exit /b 1)
rem Headless physics/rules check (no window); the report is printed, not fatal.
if not exist obj mkdir obj
if exist obj\selftest.txt del /q obj\selftest.txt
start "" /wait pinny.exe -selftest obj\selftest.txt
if exist obj\selftest.txt (type obj\selftest.txt) else (echo selftest did not run)
rem Screenshots of the autopilot in a hidden window to shots\pinny_*.png; not fatal.
if not exist shots mkdir shots
del /q shots\pinny_*.png >nul 2>nul
start "" /wait pinny.exe -shot shots\pinny
if exist shots\pinny_play.png (echo screenshots saved to shots\) else (echo screenshots were not saved)
echo BUILD OK
exit /b 0
