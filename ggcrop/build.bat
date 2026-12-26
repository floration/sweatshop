@echo off
rem Builds ggcrop.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
setlocal
cd /d "%~dp0"
if not exist src\font_nokia.inc powershell -NoProfile -Command "[IO.File]::WriteAllText('src\font_nokia.inc', ([IO.File]::ReadAllBytes('assets\nokiafc22.ttf') -join ','))"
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
rc /nologo /fo obj\ggcrop.res src\ggcrop.rc || goto failed
set "CC=cl /nologo /std:c++17 /O2 /MT /GL /Gw /EHsc /W3 /utf-8 /wd4244 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Isrc /Foobj\"
set "LIBS=obj\ggcrop.res /link /SUBSYSTEM:WINDOWS /LTCG /OPT:REF,ICF user32.lib gdi32.lib shell32.lib comdlg32.lib winmm.lib ole32.lib d3d11.lib mfplat.lib mfreadwrite.lib mfuuid.lib strmiids.lib"
call :unlock ggcrop.exe
%CC% /Feggcrop.exe src\main.cpp %LIBS% || goto failed
if exist obj\autotest (%CC% /Feobj\ggcrop_test.exe tests\test.cpp %LIBS% || goto failed)
goto built

:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
windres src/ggcrop.rc obj/ggcrop_res.o || goto failed
set "CC=g++ -std=c++17 -O2 -static -municode -mwindows -Isrc"
set "LIBS=obj/ggcrop_res.o -lgdi32 -luser32 -lshell32 -lcomdlg32 -lwinmm -lole32 -ld3d11 -lmfplat -lmfreadwrite -lmfuuid -lstrmiids -luuid"
call :unlock ggcrop.exe
%CC% -o ggcrop.exe src/main.cpp %LIBS% || goto failed
if exist obj\autotest (%CC% -o obj/ggcrop_test.exe tests/test.cpp %LIBS% || goto failed)

:built
if not exist ggcrop.exe goto failed
rem Developer self test: only when obj\autotest exists (obj\ is never committed). See tests\test.cpp
if not exist obj\autotest goto ship
start "" /wait /low obj\ggcrop_test.exe
if errorlevel 1 echo THE SELF TEST REPORTED A FAILURE
findstr /b icons obj\autotest >nul && goto ship
findstr /b bench obj\autotest >nul && (type test_results\bench.log & goto ship)
type test_results\test.log
rem second opinion: which frames does a browser show?
powershell -NoProfile -ExecutionPolicy Bypass -File tools\browser_check.ps1

:ship
call :unlock ggcrop_prebuilt.exe
copy /y ggcrop.exe ggcrop_prebuilt.exe >nul || goto failed
for %%s in (ggcrop_prebuilt.exe) do echo PREBUILT SIZE %%~zs bytes
call :linux || echo THE LINUX VERSION WAS NOT BUILT, ggcrop_linux is the old one
echo BUILD OK
exit /b 0

:linux
rem Zig compiles C++ for Linux from here. It is fetched once into obj\zig
set "TEST="
if exist obj\autotest_linux set "TEST=-Test"
if not exist obj\zig\zig.exe powershell -NoProfile -ExecutionPolicy Bypass -File tools\get_linux_tools.ps1 %TEST%
if not exist obj\zig\zig.exe exit /b 1
set "ZIG_GLOBAL_CACHE_DIR=%CD%\obj\zigcache"
set "ZIG_LOCAL_CACHE_DIR=%CD%\obj\zigcache"
set "ZIG=obj\zig\zig.exe c++ -target x86_64-linux-musl -std=c++17 -O2 -static -s -Wall -Isrc"
%ZIG% -o obj/ggcrop_linux src/main.cpp || exit /b 1
if defined TEST (%ZIG% -Wno-format-security -o obj/ggcrop_test_linux tests/test.cpp || exit /b 1)
rem what build.sh does on a normal distribution should compile too
if defined TEST (obj\zig\zig.exe c++ -target x86_64-linux-gnu -std=c++17 -O2 -pthread -Isrc -o obj/ggcrop_glibc src/main.cpp || exit /b 1)
copy /y obj\ggcrop_linux ggcrop_linux >nul || exit /b 1
for %%s in (ggcrop_linux) do echo LINUX SIZE %%~zs bytes
if not defined TEST exit /b 0
rem WSL often can't look up names, so the script gets the address of Ubuntu's package server
set "IP="
if not exist obj\xvfb\root\usr\bin\Xvfb_here for /f %%a in ('powershell -NoProfile -Command "([Net.Dns]::GetHostAddresses('archive.ubuntu.com') | Where-Object AddressFamily -eq InterNetwork)[0].IPAddressToString"') do set "IP=%%a"
start "" /b /wait /low wsl -e sh tools/linux_test.sh %IP%
exit /b 0

:unlock
rem a running copy keeps its exe locked, but Windows still lets it be renamed
if not exist "%~1" exit /b 0
del /q "%~1" >nul 2>nul
if exist "%~1" move /y "%~1" "obj\%~n1.running%RANDOM%.exe" >nul 2>nul
exit /b 0

:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1

:failed
echo BUILD FAILED
exit /b 1
