@echo off
rem Builds area69.exe and area69_dates.exe (the date card puzzles, src\dates) with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
rem The art (assets\art.bin) is made by the Blender scripts in tools\ and committed; see README.txt.
setlocal
cd /d "%~dp0"
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\beamr\vkheaders xcopy /e /i /q /y ..\beamr\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
if not exist assets\256_bytes.otf (echo BUILD FAILED: assets\256_bytes.otf missing & exit /b 1)
if not exist assets\crt.ttf.z (echo BUILD FAILED: assets\crt.ttf.z missing, run tools\font.py & exit /b 1)
if not exist assets\fonts.bin (echo BUILD FAILED: assets\fonts.bin missing, run tools\font.py & exit /b 1)
if not exist assets\art.bin (echo BUILD FAILED: assets\art.bin missing, run tools\pack.py & exit /b 1)
if not exist obj mkdir obj
if not exist src\spv mkdir src\spv
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
:compiler
rem A running game locks its exe; Windows still lets a running exe be renamed, so move locked ones aside.
del /q area69_old*.exe >nul 2>nul
if exist area69.exe del /q area69.exe >nul 2>nul
if exist area69.exe ren area69.exe area69_old%RANDOM%.exe
if exist area69_dates.exe del /q area69_dates.exe >nul 2>nul
if exist area69_dates.exe ren area69_dates.exe area69_old%RANDOM%.exe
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
rc /nologo /fo obj\area69.res src\area69.rc || (echo BUILD FAILED: resources & exit /b 1)
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Fearea69.exe src\main.cpp obj\area69.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib || (echo BUILD FAILED & exit /b 1)
rc /nologo /fo obj\dates.res src\dates\dates.rc || (echo BUILD FAILED: resources & exit /b 1)
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\dates_ /Fearea69_dates.exe src\dates\main.cpp obj\dates.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
windres src\area69.rc -Isrc -o obj\area69_res.o || (echo BUILD FAILED: resources & exit /b 1)
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o area69.exe src/main.cpp obj/area69_res.o -lwinmm -lgdi32 -luser32 || (echo BUILD FAILED & exit /b 1)
windres src\dates\dates.rc -Isrc\dates -o obj\dates_res.o || (echo BUILD FAILED: resources & exit /b 1)
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o area69_dates.exe src/dates/main.cpp obj/dates_res.o -lwinmm -lgdi32 -luser32
goto done
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
rem Self test, only when obj\autotest exists: text checks, bots and pictures of every page in obj\, no window
if exist obj\autotest if not exist obj\autotest_dates (
  start /wait /low "" area69.exe --test
  type obj\test.txt
)
rem The same for the dates: obj\autotest_dates runs the self test, and with obj\tune it looks for better puzzle numbers instead
if exist obj\autotest_dates (
  start /wait /low "" area69_dates.exe --test
  if exist obj\guide (echo GUIDE WRITTEN) else if exist obj\tune (type obj\tune.txt) else type obj\test_dates.txt
)
if exist area69_prebuilt.exe del /q area69_prebuilt.exe >nul 2>nul
if exist area69_prebuilt.exe ren area69_prebuilt.exe area69_oldpre%RANDOM%.exe
copy /y area69.exe area69_prebuilt.exe >nul || (echo BUILD FAILED: could not copy area69_prebuilt.exe & exit /b 1)
if exist area69_dates_prebuilt.exe del /q area69_dates_prebuilt.exe >nul 2>nul
if exist area69_dates_prebuilt.exe ren area69_dates_prebuilt.exe area69_oldpre%RANDOM%.exe
copy /y area69_dates.exe area69_dates_prebuilt.exe >nul || (echo BUILD FAILED: could not copy area69_dates_prebuilt.exe & exit /b 1)
for %%f in (area69_prebuilt.exe area69_dates_prebuilt.exe) do echo PREBUILT SIZE %%~zf
echo BUILD OK
exit /b 0
