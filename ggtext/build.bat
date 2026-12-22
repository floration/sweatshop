@echo off
rem Builds ggtext.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj
if not exist src\imported\smith mkdir src\imported\smith
if not exist src\imported\funt mkdir src\imported\funt
if not exist assets\fonts mkdir assets\fonts
set "ZD="
if exist ..\link\uploads\Zeldadx.fon set "ZD=ZELDADX"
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
rem step 1: collect the fonts and effects of the neighbouring projects (keeps what is here when they are missing)
cl /nologo /std:c++17 /O1 /MT /EHsc /Foobj\ /Feobj\import.exe tools\import.cpp || goto fail
obj\import.exe || goto fail
rem step 2: put the font files and shaders into a resource
if defined ZD (rc /nologo /d %ZD% /fo obj\fonts.res src\fonts.rc) else (rc /nologo /fo obj\fonts.res src\fonts.rc)
if errorlevel 1 goto fail
rem step 3: the editor
cl /nologo /MP /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4267 /wd4305 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Foobj\ /Feggtext.exe src\main.cpp src\fontgen.cpp src\funt.cpp obj\fonts.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib imm32.lib advapi32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O1 -static -o obj/import.exe tools/import.cpp || goto fail
obj\import.exe || goto fail
if defined ZD (windres -D%ZD% -Isrc -o obj/fonts_res.o src/fonts.rc) else (windres -Isrc -o obj/fonts_res.o src/fonts.rc)
if errorlevel 1 goto fail
g++ -std=c++17 -O2 -static -mwindows -o ggtext.exe src/main.cpp src/fontgen.cpp src/funt.cpp obj/fonts_res.o -limm32 -lgdi32 -luser32 -ladvapi32
goto done
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:fail
echo BUILD FAILED
exit /b 1
:done
if errorlevel 1 goto fail
rem set GGTEXT_SELFTEST=1 to run the self test. Logs and pictures end up in obj\. The parts don't depend on each other, so
rem fonts and effects run side by side; the editor part (with a 1 GB timing run in %TEMP%) goes first, alone, to time it fairly.
if not "%GGTEXT_SELFTEST%"=="1" goto copy
del /q obj\selftest_*.log 2>nul
start /wait "" ggtext.exe --selftest core
set "PARTS=fonts text paint look pic0 pic1 pic2 pic3"
for %%p in (%PARTS%) do start "" ggtext.exe --selftest %%p
set /a tries=0
:waiting
ping -n 2 127.0.0.1 >nul
set /a tries+=1
set "BUSY="
for %%p in (%PARTS%) do (findstr /b "END" obj\selftest_%%p.log >nul 2>nul || set "BUSY=%%p")
if defined BUSY if %tries% lss 100 goto waiting
if defined BUSY echo FAIL self test part %BUSY% never finished
type obj\selftest_*.log 2>nul
:copy
copy /y ggtext.exe ggtext_prebuilt.exe >nul || (echo BUILD FAILED: could not copy ggtext_prebuilt.exe & exit /b 1)
for %%i in (ggtext_prebuilt.exe) do echo PREBUILT SIZE %%~zi bytes
echo BUILD OK
exit /b 0
