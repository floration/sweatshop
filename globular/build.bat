@echo off
rem Builds globular.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
rem Development extras (off unless the flag file exists, and the flag is removed after one use):
rem   obj\do_sim    also build and run the headless balance test (src\simtest.cpp) and print its timeline
rem   obj\do_shots  also run the game in screenshot mode, writing PNGs to obj\shots
setlocal
cd /d "%~dp0"
rem The vendored Vulkan headers come from a sibling project the first time (they are committed afterwards).
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\beamr\vkheaders xcopy /e /i /q /y ..\beamr\vkheaders vkheaders >nul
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
if not exist obj mkdir obj
rem A running game locks its exe; Windows still lets a running exe be renamed, so move locked ones aside.
del /q globular_old*.exe >nul 2>nul
if exist globular.exe del /q globular.exe >nul 2>nul
if exist globular.exe ren globular.exe globular_old%RANDOM%.exe
where cl >nul 2>nul && goto msvc
set "VSI=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
if not exist "%VSI%\vswhere.exe" goto gcc
set "VS="
for /f "usebackq delims=" %%i in (`"%VSI%\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS goto gcc
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
where cl >nul 2>nul || goto gcc
:msvc
if not exist obj\do_sim goto msvcmain
del /q obj\do_sim >nul 2>nul
echo Building balance test
cl /nologo /std:c++17 /O2 /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /Foobj\ /Feobj\simtest.exe src\simtest.cpp >obj\simbuild.log
if errorlevel 1 (type obj\simbuild.log & echo SIM BUILD FAILED & goto msvcmain)
obj\simtest.exe 4 >obj\sim.txt 2>&1
echo sim exit code %errorlevel%
type obj\sim.txt
:msvcmain
echo Building with Visual C++
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Feglobular.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
if exist obj\do_sim (
  echo Building balance test
  g++ -std=c++17 -O2 -o obj/simtest.exe src/simtest.cpp && obj\simtest.exe 4
  del /q obj\do_sim >nul 2>nul
)
echo Building with g++
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o globular.exe src/main.cpp -lwinmm -lgdi32 -luser32
goto done
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
if exist globular_prebuilt.exe del /q globular_prebuilt.exe >nul 2>nul
if exist globular_prebuilt.exe ren globular_prebuilt.exe globular_oldpre%RANDOM%.exe
copy /y globular.exe globular_prebuilt.exe >nul || (echo BUILD FAILED: could not copy globular_prebuilt.exe & exit /b 1)
if exist obj\do_shots (
  del /q obj\do_shots >nul 2>nul
  if not exist obj\shots mkdir obj\shots
  echo Taking screenshots
  start "" /wait globular.exe --shots obj\shots
  dir /b obj\shots
)
echo BUILD OK
exit /b 0
