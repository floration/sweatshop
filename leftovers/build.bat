@echo off
rem Packs the cocainediesel folder into one exe: cocainediesel_prebuilt.exe
rem Needs Visual Studio or its Build Tools. This does not rebuild the game itself.
setlocal
cd /d "%~dp0"
where cl >nul 2>nul && goto msvc
set "VSI=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
if not exist "%VSI%\vswhere.exe" goto none
set "VS="
for /f "usebackq delims=" %%i in (`"%VSI%\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS goto none
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
where cl >nul 2>nul || goto none
:msvc
if not exist obj mkdir obj
echo Building the launcher
rc /nologo /fo obj\launcher.res launcher\launcher.rc || goto fail
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /D_CRT_SECURE_NO_WARNINGS /Foobj\ /Feobj\launcher.exe launcher\main.cpp obj\launcher.res /link /SUBSYSTEM:WINDOWS user32.lib shell32.lib ole32.lib comctl32.lib cabinet.lib || goto fail
echo DLLs the game itself needs:
dumpbin /nologo /dependents cocainediesel\client.exe | findstr /i ".dll"
echo Packing the game
start "" /wait obj\launcher.exe --pack cocainediesel cocainediesel.exe
set "RESULT=%errorlevel%"
type obj\launcher.log
if not "%RESULT%"=="0" goto fail
start "" /wait cocainediesel.exe --selftest cocainediesel obj\selftest
set "RESULT=%errorlevel%"
type obj\launcher.log
if not "%RESULT%"=="0" goto fail
for %%f in (cocainediesel.exe) do if %%~zf geq 100000000 (echo Too big for GitHub: %%~zf bytes & goto fail)
copy /y cocainediesel.exe cocainediesel_prebuilt.exe >nul || goto fail
for %%f in (cocainediesel_prebuilt.exe) do echo PREBUILT SIZE %%~zf bytes
echo BUILD OK
exit /b 0
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
:fail
echo BUILD FAILED
exit /b 1
