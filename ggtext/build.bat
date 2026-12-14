@echo off
rem Builds ggtext.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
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
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Foobj\ /Feggtext.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib comdlg32.lib shell32.lib imm32.lib advapi32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -mwindows -o ggtext.exe src/main.cpp -lcomdlg32 -lshell32 -limm32 -lgdi32 -luser32 -ladvapi32
goto done
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
rem set GGTEXT_SELFTEST=1 to run the self test (piece table checks + a 1 GB open/save timing run in %TEMP%)
if not "%GGTEXT_SELFTEST%"=="1" goto copy
start /wait "" ggtext.exe --selftest
if exist selftest.log type selftest.log
:copy
copy /y ggtext.exe ggtext_prebuilt.exe >nul || (echo BUILD FAILED: could not copy ggtext_prebuilt.exe & exit /b 1)
echo BUILD OK
exit /b 0
