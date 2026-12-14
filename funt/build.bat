@echo off
rem Builds funt.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem No libraries: images load and save through WIC, which ships with Windows.
setlocal
cd /d "%~dp0"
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
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /DUNICODE /D_UNICODE /Foobj\ /Fefunt.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib ole32.lib windowscodecs.lib comdlg32.lib shell32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -municode -mwindows -DUNICODE -D_UNICODE -o funt.exe src/main.cpp -luser32 -lgdi32 -lole32 -lwindowscodecs -lcomdlg32 -lshell32 -luuid
goto done
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
copy /y funt.exe funt_prebuilt.exe >nul || (echo BUILD FAILED: could not copy funt_prebuilt.exe & exit /b 1)
rem Developer self test: if selftest.on exists, render every effect to test_out\sheet*.png
if exist selftest.on (
  echo Running self test
  start /wait "" funt.exe --selftest "%~dp0test_out"
  if exist test_out\times.txt type test_out\times.txt
)
echo BUILD OK
exit /b 0
