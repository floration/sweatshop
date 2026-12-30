@echo off
rem Builds gg3d22d.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem Then runs its self test in an off-screen window (results in test_results\). "build.bat notest" skips that.
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj

rem three.js 0.160.0 lives in web\vendor. It is committed; this only downloads files that are missing.
set "CDN=https://cdn.jsdelivr.net/npm/three@0.160.0"
call :fetch build/three.module.min.js three.module.min.js || exit /b 1
call :fetch LICENSE LICENSE || exit /b 1
for %%f in (loaders/FBXLoader.js loaders/GLTFLoader.js libs/fflate.module.js curves/NURBSCurve.js curves/NURBSUtils.js utils/BufferGeometryUtils.js) do call :fetch examples/jsm/%%f %%f || exit /b 1
if not exist assets\icon.ico powershell -NoProfile -ExecutionPolicy Bypass -File tools\mkicon.ps1
if not exist assets\icon.ico (echo BUILD FAILED: could not draw assets\icon.ico & exit /b 1)
powershell -NoProfile -ExecutionPolicy Bypass -File tools\mkpalettes.ps1 || (echo BUILD FAILED: palettes & exit /b 1)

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
if exist gg3d22d.exe del /q gg3d22d.exe
rc /nologo /i . /fo obj\app.res src\app.rc || (echo BUILD FAILED: resources & exit /b 1)
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /utf-8 /Isrc /Foobj\ /Fegg3d22d.exe src\main.cpp obj\app.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib ole32.lib advapi32.lib shlwapi.lib ws2_32.lib bcrypt.lib dwmapi.lib uuid.lib crypt32.lib winhttp.lib || (echo BUILD FAILED & exit /b 1)
goto built
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
if exist gg3d22d.exe del /q gg3d22d.exe
windres -I . -O coff -o obj\app.o src\app.rc || (echo BUILD FAILED: resources & exit /b 1)
g++ -std=c++17 -O2 -static -mwindows -municode -Isrc -o gg3d22d.exe src/main.cpp obj/app.o -luser32 -lgdi32 -lshell32 -lole32 -ladvapi32 -lshlwapi -lws2_32 -lbcrypt -ldwmapi -luuid -lcrypt32 -lwinhttp || (echo BUILD FAILED & exit /b 1)
goto built
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1

:built
if not exist gg3d22d.exe (echo BUILD FAILED: no gg3d22d.exe & exit /b 1)
if /i "%~1"=="notest" goto done
echo Running the self test
if not exist test_results mkdir test_results
powershell -NoProfile -ExecutionPolicy Bypass -File tools\selftest.ps1
set "RC=%errorlevel%"
if exist obj\test_bake\output xcopy /y /q /s /i obj\test_bake\output test_results\bake /exclude:tools\noframes.txt >nul
if not "%RC%"=="0" (echo BUILD FAILED: %RC% self test part^(s^) failed & exit /b 1)
:done
copy /y gg3d22d.exe gg3d22d_prebuilt.exe >nul || (echo BUILD FAILED: could not copy gg3d22d_prebuilt.exe & exit /b 1)
for %%f in (gg3d22d_prebuilt.exe) do echo PREBUILT SIZE %%~zf
echo BUILD OK
exit /b 0

:fetch
set "DST=web\vendor\%~2"
set "DST=%DST:/=\%"
if exist "%DST%" exit /b 0
for %%d in ("%DST%") do if not exist "%%~dpd" mkdir "%%~dpd"
echo Downloading %~2
curl -sfL -o "%DST%" "%CDN%/%~1" && exit /b 0
if exist "%DST%" del /q "%DST%"
echo BUILD FAILED: could not download %~2
exit /b 1
