@echo off
rem Builds fontsmith.exe, runs it to regenerate every font in ttf\, then loads them all through Windows (GDI+)
rem to check them and draws the specimen sheets in specimens\.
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
cl /nologo /std:c++17 /O2 /fp:fast /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Foobj\ /Fefontsmith.exe src\main.cpp
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -pthread -o fontsmith.exe src/main.cpp
goto done
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
copy /y fontsmith.exe fontsmith_prebuilt.exe >nul || (echo BUILD FAILED: could not copy fontsmith_prebuilt.exe & exit /b 1)
echo Generating fonts
"%~dp0fontsmith.exe" || (echo BUILD FAILED: font generation & exit /b 1)
echo Checking fonts with Windows and drawing specimens
powershell -NoProfile -ExecutionPolicy Bypass -File tools\specimen.ps1 "%CD%" || (echo BUILD FAILED: a font did not load & exit /b 1)
echo BUILD OK
exit /b 0
