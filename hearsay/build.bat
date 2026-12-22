@echo off
rem Builds hearsay.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
rem If a test_results folder exists, the headless self test runs too (and staged screenshots if test_results\shots.flag exists).
setlocal
cd /d "%~dp0"
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders\vulkan\vulkan_core.h xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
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
rem src\samples.bin holds the cut recordings and is committed. It is rebuilt if missing, or if the cut list changed since it was last cut here.
if not exist src\samples.bin goto bake
if not exist obj\raw\fetched.txt goto havesamples
fc /b tools\cuts.txt obj\cuts_used.txt >nul 2>nul && goto havesamples
:bake
echo Cutting the recordings
if not exist obj\raw\fetched.txt echo Fetching them from archive.org first
if not exist obj\raw\fetched.txt curl -K tools\sources.curl && echo ok>obj\raw\fetched.txt
if not exist obj\raw\fetched.txt (echo BUILD FAILED: could not download the recordings & exit /b 1)
cl /nologo /std:c++17 /O2 /EHsc /W3 /wd4244 /wd4267 /Foobj\bake.obj /Feobj\bake.exe tools\bake.cpp /link user32.lib gdi32.lib || (echo BUILD FAILED: bake tool & exit /b 1)
if not exist obj\survey mkdir obj\survey
if not exist obj\survey\survey.txt obj\bake.exe survey obj\raw obj\survey
obj\bake.exe cut obj\raw tools\cuts.txt src\samples.bin obj\survey || (echo BUILD FAILED: cutting the recordings & exit /b 1)
copy /y tools\cuts.txt obj\cuts_used.txt >nul
:havesamples
rc /nologo /i src /fo obj\app.res src\app.rc || (echo BUILD FAILED: resources & exit /b 1)
cl /nologo /MP /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Fehearsay.exe src\main.cpp microhrtf\nanohrtf.cpp obj\app.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib ws2_32.lib advapi32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
if not exist obj mkdir obj
windres -I src -O coff -o obj\app.o src\app.rc || (echo BUILD FAILED: resources & exit /b 1)
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o hearsay.exe src/main.cpp microhrtf/nanohrtf.cpp obj/app.o -lws2_32 -lwinmm -lgdi32 -luser32 -ladvapi32
goto done
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
if not exist test_results\ goto copy
rem Four things that don't depend on each other, so they run side by side: arenas and sound, gun and bots, network, screenshots.
echo Running the self test
del /q shots.log selftest1.log selftest2.log selftest3.log >nul 2>nul
if exist test_results\shots.flag start "" hearsay.exe -shots
start "" hearsay.exe -selftest2
start "" hearsay.exe -selftest3
start "" /wait hearsay.exe -selftest1
set /a TRIES=0
:waitall
set "WAITING="
findstr /b /c:"self test:" selftest2.log >nul 2>nul || set "WAITING=1"
findstr /b /c:"self test:" selftest3.log >nul 2>nul || set "WAITING=1"
if exist test_results\shots.flag findstr /b /c:"validation errors" shots.log >nul 2>nul || set "WAITING=1"
if not defined WAITING goto alldone
set /a TRIES+=1
if %TRIES% gtr 60 (type selftest2.log & type selftest3.log & type shots.log & echo BUILD FAILED: a test never finished & exit /b 1)
ping -n 2 127.0.0.1 >nul
goto waitall
:alldone
type selftest1.log
type selftest2.log
type selftest3.log
if exist test_results\shots.flag type shots.log
findstr /b /c:"self test: 0 failed" selftest3.log >nul || (echo BUILD FAILED: self test & exit /b 1)
findstr /b /c:"self test: 0 failed" selftest1.log >nul || (echo BUILD FAILED: self test & exit /b 1)
findstr /b /c:"self test: 0 failed" selftest2.log >nul || (echo BUILD FAILED: self test & exit /b 1)
set "PICS=0"
if exist test_results\shots.flag for /f "delims=" %%n in ('findstr /b /c:"screenshot " shots.log') do set /a PICS+=1
if exist test_results\shots.flag if not "%PICS%"=="6" (echo BUILD FAILED: %PICS% of 6 screenshots & exit /b 1)
if exist obj\bake.exe if exist test_results\demo.wav obj\bake.exe survey test_results test_results
:copy
copy /y hearsay.exe hearsay_prebuilt.exe >nul || (echo BUILD FAILED: could not copy hearsay_prebuilt.exe & exit /b 1)
for %%f in (hearsay_prebuilt.exe) do echo hearsay_prebuilt.exe is %%~zf bytes
echo BUILD OK
exit /b 0
