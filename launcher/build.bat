@echo off
rem Builds launcher.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj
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
call :unlock launcher.exe
rem probe.dll goes inside the launcher, so it comes first
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /utf-8 /wd4244 /wd4267 /wd4996 /LD /Ivkheaders /Foobj\ /Feobj\probe.dll src\probe\probe.cpp /link user32.lib || goto fail
rc /nologo /i src /i obj /fo obj\launcher.res src\launcher.rc || goto fail
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /utf-8 /wd4244 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Isrc /Ivkheaders /Foobj\ /Felauncher.exe src\main.cpp obj\launcher.res /link /SUBSYSTEM:WINDOWS winhttp.lib bcrypt.lib gdiplus.lib gdi32.lib user32.lib shell32.lib ole32.lib advapi32.lib winmm.lib || goto fail
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
call :unlock launcher.exe
g++ -std=c++17 -O2 -s -static -shared -Ivkheaders -o obj/probe.dll src/probe/probe.cpp || goto fail
windres src\launcher.rc -I src -I obj obj\launcher.o || goto fail
g++ -std=c++17 -O2 -s -static -mwindows -municode -Isrc -Ivkheaders -o launcher.exe src/main.cpp obj/launcher.o -lwinhttp -lbcrypt -lgdiplus -lgdi32 -luser32 -lshell32 -lole32 -ladvapi32 -lwinmm -luuid || goto fail
goto done
:unlock
rem A running launcher keeps its exe locked, but Windows still lets it be renamed: move it into obj\ so the build can write a new one.
if not exist "%~1" exit /b 0
2>nul (>>"%~1" call ) && exit /b 0
move /y "%~1" "obj\%~n1.running%RANDOM%.exe" >nul 2>nul
exit /b 0
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:fail
echo BUILD FAILED
exit /b 1
:done
rem The self-test needs no internet. Its results land in obj\test\selftest.txt.
set "SWEATSHOP_HOME=%CD%\obj\test"
start "" /wait launcher.exe --selftest
if errorlevel 1 (type obj\test\selftest.txt & goto fail)
copy /y launcher.exe launcher_prebuilt.exe >nul || goto fail
for %%f in (launcher_prebuilt.exe) do echo PREBUILT SIZE %%~zf bytes
echo BUILD OK
exit /b 0
