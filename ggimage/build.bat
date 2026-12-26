@echo off
rem Builds ggimage.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj
rem a running copy keeps its exe locked, but Windows still lets it be renamed
for %%f in (ggimage ggimage_prebuilt) do (
  if exist %%f.exe move /y %%f.exe obj\%%f.old.exe >nul 2>nul
  if exist %%f.exe move /y %%f.exe obj\%%f.old%RANDOM%.exe >nul 2>nul
)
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
set "CC=cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /utf-8 /wd4244 /wd4267 /wd4996 /Isrc /Foobj\"
set "LIBS=/link /SUBSYSTEM:WINDOWS /OPT:REF,ICF user32.lib gdi32.lib ole32.lib shlwapi.lib windowscodecs.lib"
%CC% /Feggimage.exe src\main.cpp %LIBS% || goto failed
if exist obj\autotest (%CC% /Feobj\ggimage_test.exe tests\test.cpp %LIBS% || goto failed)
goto built

:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
set "CC=g++ -std=c++17 -O2 -static -municode -mwindows -Isrc"
set "LIBS=-luser32 -lgdi32 -lole32 -lshlwapi -lwindowscodecs -luuid"
%CC% -o ggimage.exe src/main.cpp %LIBS% || goto failed
if exist obj\autotest (%CC% -o obj/ggimage_test.exe tests/test.cpp %LIBS% || goto failed)

:built
if not exist ggimage.exe goto failed
rem Developer self test: only when obj\autotest exists (obj\ is never committed). See tests\test.cpp
if not exist obj\autotest goto ship
start "" /wait /low obj\ggimage_test.exe
if errorlevel 1 echo THE SELF TEST REPORTED A FAILURE
type test_results\test.log

:ship
copy /y ggimage.exe ggimage_prebuilt.exe >nul || goto failed
for %%s in (ggimage_prebuilt.exe) do echo PREBUILT SIZE %%~zs bytes
echo BUILD OK
exit /b 0

:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1

:failed
echo BUILD FAILED
exit /b 1
