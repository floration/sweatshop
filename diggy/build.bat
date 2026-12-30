@echo off
rem Builds diggy.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem The generator in src\grow comes from ..\ggscapes, is compiled in and grows the plants and machines.
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj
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
rem src\grow is a copy of the model generator of ..\ggscapes. If it is missing, fetch the last committed one.
if exist src\grow\grow.h goto havegrow
echo Copying the model generator from ggscapes
if not exist src\grow mkdir src\grow
for /f %%f in ('git ls-tree --full-tree --name-only HEAD:ggscapes/src ^| findstr /b "grow plants earth scape orbs ubxsky base"') do git show HEAD:ggscapes/src/%%f > src\grow\%%f
:havegrow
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
call :unlock diggy.exe
set "CLF=/nologo /c /std:c++17 /O2 /Gw /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /wd4838 /D_CRT_SECURE_NO_WARNINGS /D_WIN32_WINNT=0x0A00 /DNOMINMAX /Foobj\"
cl %CLF% /Isrc\grow src\models.cpp || goto done
cl %CLF% /Ivkheaders src\main.cpp || goto done
link /nologo /SUBSYSTEM:WINDOWS /OPT:REF /OUT:diggy.exe obj\main.obj obj\models.obj user32.lib gdi32.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
call :unlock diggy.exe
g++ -std=c++17 -O2 -DNOMINMAX -Isrc/grow -c -o obj/models.o src/models.cpp || goto done
g++ -std=c++17 -O2 -static -mwindows -DNOMINMAX -Ivkheaders -o diggy.exe src/main.cpp obj/models.o -lwinmm -lgdi32 -luser32
goto done
:unlock
rem A running game keeps its exe locked, but Windows still lets it be renamed: move it into obj\ so the build can write a new one.
if not exist "%~1" exit /b 0
2>nul (>>"%~1" call ) && exit /b 0
move /y "%~1" "obj\%~n1.running%RANDOM%.exe" >nul 2>nul
exit /b 0
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
call :unlock diggy_prebuilt.exe
copy /y diggy.exe diggy_prebuilt.exe >nul || (echo BUILD FAILED: could not copy diggy_prebuilt.exe & exit /b 1)
rem Developer self-test: only when obj\autotest exists (obj\ is never committed). Plays by script, writes test_results\ with numbers and pictures
if exist obj\autotest (
  if not exist test_results mkdir test_results
  start "" /wait /belownormal diggy.exe --test
  type test_results\log.txt
)
echo BUILD OK
exit /b 0
