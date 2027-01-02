@echo off
rem Builds sort-slop.exe with whatever C++ compiler this PC has: Visual Studio or its Build Tools first, then g++.
rem With the Vulkan SDK installed the shaders are recompiled into src\spv first; otherwise the committed ones are used.
rem Developer extras, each used up by one build: bake.req (settle the piles again, data\piles.bin), shots.req (pictures into shots\).
setlocal
cd /d "%~dp0"
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
if not exist obj mkdir obj
if not exist data mkdir data
if not exist src\spv mkdir src\spv
for %%s in (base.h mesh.h) do if not exist src\%%s if exist ..\dwc-1\src\%%s copy /y ..\dwc-1\src\%%s src\ >nul
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
:compiler
set "CC="
where cl >nul 2>nul && set "CC=msvc"
if defined CC goto build
set "VSI=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
if not exist "%VSI%\vswhere.exe" goto gcc
set "VS="
for /f "usebackq delims=" %%i in (`"%VSI%\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS goto gcc
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
where cl >nul 2>nul && set "CC=msvc"
if defined CC goto build
:gcc
where g++ >nul 2>nul || goto none
set "CC=gcc"
:build
if not exist data\piles.bin type nul > bake.req
if not exist data\piles.bin echo none> data\piles.bin
echo Compiling %time%
call :make || goto failed
if not exist bake.req goto test
echo Settling the piles %time%
start "" /low /wait sort-slop.exe --bake
set "BAD=%errorlevel%"
type obj\bake.log
if not "%BAD%"=="0" (echo BUILD FAILED: the piles did not settle & exit /b 1)
del bake.req
call :make || goto failed
:test
echo Testing %time%
start "" /low /wait sort-slop.exe --selftest
set "BAD=%errorlevel%"
type obj\selftest.log
if not exist shots.req goto tested
start "" /low /wait sort-slop.exe --shots
type obj\shots.log
del shots.req
:tested
echo Tested %time%
if not "%BAD%"=="0" (echo BUILD FAILED: a test did not pass & exit /b 1)
copy /y sort-slop.exe sort-slop_prebuilt.exe >nul || (echo BUILD FAILED: could not copy sort-slop_prebuilt.exe & exit /b 1)
echo BUILD OK
exit /b 0
:make
if "%CC%"=="gcc" (
  windres -i src/pack.rc -o obj/pack.o || exit /b 1
  g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o sort-slop.exe src/main.cpp obj/pack.o -lwinmm -lgdi32 -luser32 || exit /b 1
) else (
  rc /nologo /i . /fo obj\pack.res src\pack.rc || exit /b 1
  cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /DNOMINMAX /Ivkheaders /Foobj\ /Fesort-slop.exe src\main.cpp obj\pack.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib || exit /b 1
)
exit /b 0
:failed
echo BUILD FAILED
exit /b 1
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
