@echo off
rem Builds moles.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
rem There are no labels in here on purpose: cmd can miss them when the file has Unix line endings, and carries on somewhere else.
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj
if not exist src\spv mkdir src\spv
rem The font is Double Homicide (from goochie), baked into the exe
if not exist src\font_doublehomicide.inc powershell -NoProfile -Command "[IO.File]::WriteAllText('src\font_doublehomicide.inc', ([IO.File]::ReadAllBytes('assets\doublehomicide.ttf') -join ','))"

set "GLSLC="
for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if defined GLSLC echo Compiling shaders
if defined GLSLC for %%f in (shaders\*.vert shaders\*.frag) do "%GLSLC%" --target-env=vulkan1.0 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || (echo BUILD FAILED: shader did not compile & exit /b 1)

set "CC="
set "VS="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
where cl >nul 2>nul && set "CC=cl"
if not defined CC if exist "%VSWHERE%" for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if defined VS call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
if not defined CC where cl >nul 2>nul && set "CC=cl"
if not defined CC where g++ >nul 2>nul && set "CC=g++"
if not defined CC echo BUILD FAILED: no C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
if not defined CC exit /b 1

rem A running game keeps its exe locked, but Windows still lets it be renamed: move it into obj\ so the build can write a new one.
del obj\moles.running*.exe >nul 2>nul
if exist moles.exe del moles.exe >nul 2>nul
if exist moles.exe move /y moles.exe obj\moles.running%RANDOM%.exe >nul
echo Building with %CC%
if "%CC%"=="cl" cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /w14505 /w14189 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Femoles.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
if "%CC%"=="g++" g++ -std=c++17 -O2 -mpopcnt -static -mwindows -Ivkheaders -o moles.exe src/main.cpp -lwinmm -lgdi32 -luser32 -lws2_32
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
if not exist moles.exe (echo BUILD FAILED: no moles.exe & exit /b 1)

rem Developer self-test: only when obj\autotest exists (obj\ is never committed). Checks the bitmap operations against a
rem slow per-pixel version, plays whole bot matches without a window and saves pictures to test_results\.
if exist obj\autotest (
  if not exist test_results mkdir test_results
  del /q test_results\*.png >nul 2>nul
  .\moles.exe --test
  if errorlevel 1 (type test_results\log.txt & echo BUILD FAILED: self test & exit /b 1)
  if not errorlevel 0 (type test_results\log.txt & echo BUILD FAILED: the self test crashed & exit /b 1)
  type test_results\log.txt
)

copy /y moles.exe moles_prebuilt.exe >nul 2>nul || move /y moles_prebuilt.exe obj\moles.running%RANDOM%.exe >nul
if not exist moles_prebuilt.exe copy /y moles.exe moles_prebuilt.exe >nul
fc /b moles.exe moles_prebuilt.exe >nul || (echo BUILD FAILED: could not copy moles_prebuilt.exe & exit /b 1)
echo BUILD OK with %CC%
exit /b 0
