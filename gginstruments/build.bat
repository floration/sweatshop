@echo off
rem Builds gginstruments.exe with whatever C++ compiler this PC has: Visual Studio or its Build Tools first, then g++.
rem With the Vulkan SDK installed the shaders are recompiled into src\spv first; otherwise the committed ones are used.
rem After building, the physics and acoustics are checked (gginstruments.exe --selftest). If a check fails, the build fails.
rem Optional request files (all git-ignored): compare.req reports the simulation against the recordings on I:,
rem fit.req searches material values for a while (contents: group letters and seconds, e.g. afgh 45) and updates src\fitted.h, mixes.req renders the demos, shots.req takes pictures.
setlocal
cd /d "%~dp0"
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
if not exist obj mkdir obj
if not exist src\spv mkdir src\spv
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
if not exist shaders\*.vert goto compiler
echo Compiling shaders
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
:compiler
rem if someone is running the program its file can't be overwritten, but it can be renamed: their session carries on undisturbed
if exist obj\inuse_*.exe del /q obj\inuse_*.exe >nul 2>nul
for %%f in (gginstruments.exe gginstruments_prebuilt.exe) do if exist %%f (2>nul (>>%%f (call )) || (echo %%f is in use, moving the old one aside & move /y %%f obj\inuse_%%~nf_%RANDOM%.exe >nul))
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
cl /nologo /std:c++17 /O2 /fp:precise /arch:AVX2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Fegginstruments.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib ole32.lib shell32.lib comdlg32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -mavx2 -mfma -static -mwindows -D_WIN32_WINNT=0x0A00 -Ivkheaders -o gginstruments.exe src/main.cpp -lwinmm -lgdi32 -luser32 -lole32 -lshell32 -lcomdlg32
goto done
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
set "FITARGS="
if exist fit.req set /p FITARGS=<fit.req
if exist fit.req (start "" /wait gginstruments.exe --fit %FITARGS% & type obj\fit.txt & del fit.req)
rem study.req: what each bowed or blown note does over time, or with "wires" in it, how soft strokes reach the snare wires
set "STUDY="
if exist study.req set /p STUDY=<study.req
if exist study.req (start "" /wait gginstruments.exe --study %STUDY% & type obj\study.txt & del study.req)
rem dynamics.req: every instrument from soft to hard, next to real soft and loud takes
rem these reports and the demo mixes don't touch each other's files, so they run side by side; shots.req measures speed and runs alone
set "JOBS="
if exist compare.req set "JOBS=,'--compare'"
if exist dynamics.req set "JOBS=%JOBS%,'--dynamics'"
if exist mixes.req set "JOBS=%JOBS%,'--mixes'"
if defined JOBS set "JOBS=%JOBS:~1%"
if defined JOBS powershell -NoProfile -Command "$p = %JOBS% | ForEach-Object { Start-Process .\gginstruments.exe $_ -PassThru }; $p | Wait-Process"
if exist dynamics.req (type obj\dynamics.txt & del dynamics.req)
if exist compare.req (type obj\compare.txt & del compare.req)
if exist mixes.req (type obj\mixes.txt & del mixes.req)
if exist shots.req (start "" /wait gginstruments.exe --shots & type obj\shots.txt & del shots.req)
set "TESTBAD="
if exist obj\selftest.txt del obj\selftest.txt
start "" /wait gginstruments.exe --selftest
if errorlevel 1 set "TESTBAD=1"
if exist obj\selftest.txt type obj\selftest.txt
if defined TESTBAD (echo BUILD FAILED: a check did not pass & exit /b 1)
copy /y gginstruments.exe gginstruments_prebuilt.exe >nul || (echo BUILD FAILED: could not copy gginstruments_prebuilt.exe & exit /b 1)
for %%f in (gginstruments_prebuilt.exe) do echo prebuilt size %%~zf bytes
if exist obj\mix_7.wav for %%f in (obj\mix_*.wav) do echo %%f %%~zf bytes
echo BUILD OK
exit /b 0
