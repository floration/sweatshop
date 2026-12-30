@echo off
rem Builds long-ladder.exe with whatever C++ compiler this PC has: Visual Studio or its Build Tools first, then g++.
rem With the Vulkan SDK installed the shaders are recompiled into src\spv first; otherwise the committed ones are used.
rem After building, the solver goes through every level (long-ladder.exe --selftest). If one is wrong, the build fails.
rem   gen.req     search for levels instead: seconds, then which kinds (see src\gen.cpp). Result in obj\gen.txt
rem   models.req  needs Blender 5.3: "pack" makes data\pack.bin again, "look" only takes pictures into obj\
rem   shots.req   also renders pictures into shots\, without a window
setlocal
cd /d "%~dp0"
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
if not exist obj mkdir obj
if not exist data mkdir data
if not exist src\spv mkdir src\spv
if not exist shaders mkdir shaders
if not exist tools mkdir tools
if exist gen.req goto compiler
if exist models.req call tools\models.bat
if errorlevel 2 exit /b 0
if errorlevel 1 exit /b 1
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
set "CF=/nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /DNOMINMAX /Ivkheaders /Foobj\"
if exist gen.req goto gen
if not exist data\pack.bin (echo BUILD FAILED: data\pack.bin is missing, run once with a models.req holding "pack" & exit /b 1)
echo Compiling %time%
if "%CC%"=="gcc" (
  windres -i src/pack.rc -o obj/pack.o || goto failed
  g++ -std=c++17 -O2 -static -mwindows -DNOMINMAX -Ivkheaders -o long-ladder.exe src/main.cpp obj/pack.o -lwinmm -lgdi32 -luser32 || goto failed
) else (
  rc /nologo /i . /fo obj\pack.res src\pack.rc || goto failed
  cl %CF% /Felong-ladder.exe src\main.cpp obj\pack.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib || goto failed
)
echo Testing %time%
start "" /low /wait long-ladder.exe --selftest
set "BAD=%errorlevel%"
type obj\selftest.log
if not exist shots.req goto tested
start "" /low /wait long-ladder.exe --shots
type obj\shots.log
del shots.req
:tested
if not "%BAD%"=="0" (echo BUILD FAILED: a test did not pass & exit /b 1)
copy /y long-ladder.exe long-ladder_prebuilt.exe >nul || (echo BUILD FAILED: could not copy long-ladder_prebuilt.exe & exit /b 1)
for %%f in (long-ladder_prebuilt.exe) do echo PREBUILT SIZE %%~zf
echo BUILD OK
exit /b 0
:gen
set /p GARGS=<gen.req
del gen.req
if "%CC%"=="gcc" (
  g++ -std=c++17 -O2 -static -DNOMINMAX -o obj/gen.exe src/gen.cpp || goto failed
) else (
  cl %CF% /Feobj\gen.exe src\gen.cpp || goto failed
)
obj\gen.exe %GARGS% || (echo SEARCH FAILED & exit /b 1)
echo SEARCH DONE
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
