@echo off
rem Builds q.exe (screenshot grabber + contact sheet maker), then runs it on snap.txt.
rem Put a game id (or the word "sheets") in only.txt to redo just that part.
setlocal
cd /d "%~dp0"
if not exist assets mkdir assets
if not exist assets\determination.ttf if exist ..\fpts\assets\determination.ttf copy /y ..\fpts\assets\determination.ttf assets\determination.ttf >nul
del /q q_old*.exe >nul 2>nul
if exist q.exe del /q q.exe >nul 2>nul
if exist q.exe ren q.exe q_old%RANDOM%.exe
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
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Foobj\ /Feq.exe src\main.cpp /link /SUBSYSTEM:CONSOLE user32.lib gdi32.lib gdiplus.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -o q.exe src/main.cpp -lgdiplus -lgdi32 -luser32
goto done
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
if exist q_prebuilt.exe del /q q_prebuilt.exe >nul 2>nul
if exist q_prebuilt.exe ren q_prebuilt.exe q_oldpre%RANDOM%.exe
copy /y q.exe q_prebuilt.exe >nul || (echo BUILD FAILED: could not copy q_prebuilt.exe & exit /b 1)
set "ONLY="
if exist only.txt set /p ONLY=<only.txt
if /i "%ONLY%"=="none" goto ok
rem Default is sheets only. Grabbing launches games and drives them with real keys/mouse, so it is opt-in.
if not defined ONLY set "ONLY=sheets"
if /i "%ONLY%"=="all" set "ONLY="
echo Running snap.txt (%ONLY%)
"%~dp0q.exe" snap.txt %ONLY%
:ok
echo BUILD OK
exit /b 0
