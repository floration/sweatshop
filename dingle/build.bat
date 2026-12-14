@echo off
rem Builds dingle.exe with Visual Studio (or its Build Tools) if present, else g++.
rem If the Vulkan SDK's glslc is installed, shaders\ are recompiled into src\spv first; otherwise the committed ones are used.
rem If a file named selftest.flag exists, the built game is run once in screenshot mode (writes shots\*.png and shots\log.txt).
setlocal
cd /d "%~dp0"
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.0 -O -mfmt=c -Ishaders -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
:compiler
rem a running copy locks the exe; Windows still allows renaming it, so move it aside
if not exist obj mkdir obj
if exist obj\dingle_old*.exe del /q obj\dingle_old*.exe >nul 2>nul
if exist dingle.exe move /y dingle.exe obj\dingle_old_%RANDOM%.exe >nul 2>nul
if exist dingle_prebuilt.exe move /y dingle_prebuilt.exe obj\dingle_old_p%RANDOM%.exe >nul 2>nul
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
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Isrc /Foobj\ /Fedingle.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -Isrc -o dingle.exe src/main.cpp -lwinmm -lgdi32 -luser32
goto done
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
copy /y dingle.exe dingle_prebuilt.exe >nul || (echo BUILD FAILED: could not copy dingle_prebuilt.exe & exit /b 1)
if exist selftest.flag (
  echo Running screenshot self-test
  if exist shots rmdir /s /q shots
  start "" /wait dingle.exe --shots
  if exist shots\log.txt (echo self-test wrote shots\) else (echo self-test produced no output)
)
echo BUILD OK
exit /b 0
