@echo off
rem Builds tall-order.exe with whatever C++ compiler this PC has: Visual Studio or its Build Tools first, then g++.
rem With the Vulkan SDK installed the shaders are recompiled into src\spv first; otherwise the committed ones are used.
rem A file shots.req renders a picture tour into shots\.
setlocal
cd /d "%~dp0"
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
if not exist obj mkdir obj
if not exist src\spv mkdir src\spv
if not exist models.req goto shaders
rem Developer extra, needs Blender 5.3: models.req holds "pack" (rebuild data\pack.bin) or "look name name" (pictures only).
set "BL=C:\Program Files\Blender Foundation\Blender 5.3\blender.exe"
if not exist "%BL%" (echo BUILD FAILED: Blender not found & exit /b 1)
set /p MARGS=<models.req
del models.req
start "" /b /wait /low /affinity 3FF "%BL%" -b --python-exit-code 1 -P tools\models.py -- %MARGS% > obj\models.log 2>&1
if errorlevel 1 (
  findstr /v /c:"Fra:" obj\models.log
  echo BUILD FAILED: models
  exit /b 1
)
findstr /c:"PACK" obj\models.log
echo %MARGS% | findstr /b "look" >nul && (echo PICTURES ONLY & exit /b 0)
:shaders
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
echo Compiling %time%
if "%CC%"=="gcc" (
  windres -i src/pack.rc -o obj/pack.o || goto failed
  g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o tall-order.exe src/main.cpp obj/pack.o -lwinmm -lgdi32 -luser32 || goto failed
) else (
  rc /nologo /i . /fo obj\pack.res src\pack.rc || goto failed
  cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Fetall-order.exe src\main.cpp obj\pack.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib || goto failed
)
echo Testing %time%
start "" /low /wait tall-order.exe --selftest
set "BAD=%errorlevel%"
type obj\selftest.log
if not exist shots.req goto tested
start "" /low /wait tall-order.exe --shots
type obj\shots.log
del shots.req
:tested
echo Tested %time%
if not "%BAD%"=="0" (echo BUILD FAILED: a test did not pass & exit /b 1)
copy /y tall-order.exe tall-order_prebuilt.exe >nul || (echo BUILD FAILED: could not copy tall-order_prebuilt.exe & exit /b 1)
echo BUILD OK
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
