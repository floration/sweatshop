@echo off
rem Builds ggimage.exe with whatever C++ compiler this PC has, Visual Studio (or its Build Tools) first, then g++;
rem and ggimage_linux with Zig, which is fetched into obj\zig when it is missing.
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj
if not exist src\vp8_tables.inc powershell -NoProfile -ExecutionPolicy Bypass -File tools\webp_tables.ps1
rem Developer self test: only when obj\autotest exists (obj\ is never committed). See tests\test.cpp
set "PARTS="
if exist obj\autotest set /p PARTS=<obj\autotest
rem the word icons only draws the icons: the candidates into icons\, the picked one into src\
if not defined PARTS goto start
if "%PARTS:icons=%"=="%PARTS%" goto start
"%ProgramFiles%\Blender Foundation\Blender 5.3\5.3\python\bin\python.exe" -I tools\icons.py
exit /b
:start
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
rc /nologo /fo obj\ggimage.res src\ggimage.rc || goto failed
set "LIBS=obj\ggimage.res user32.lib gdi32.lib ole32.lib shlwapi.lib windowscodecs.lib"
%CC% /Feggimage.exe src\main.cpp /link /SUBSYSTEM:WINDOWS /OPT:REF,ICF %LIBS% || goto failed
if defined PARTS (%CC% /Feobj\ggimage_test.exe tests\test.cpp /link /SUBSYSTEM:CONSOLE %LIBS% || goto failed)
rem the word asan: a second test program that notices every wrong access to memory
if not defined PARTS goto built
if "%PARTS:asan=%"=="%PARTS%" goto built
%CC% /Zi /Fdobj\asan.pdb /fsanitize=address /Feobj\ggimage_asan.exe tests\test.cpp /link /SUBSYSTEM:CONSOLE /INCREMENTAL:NO %LIBS% || goto failed
goto built

:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
set "CC=g++ -std=c++17 -O2 -static -Isrc"
windres src/ggimage.rc obj/ggimage_res.o || goto failed
set "LIBS=obj/ggimage_res.o -luser32 -lgdi32 -lole32 -lshlwapi -lwindowscodecs -luuid"
%CC% -municode -mwindows -o ggimage.exe src/main.cpp %LIBS% || goto failed
if defined PARTS (%CC% -o obj/ggimage_test.exe tests/test.cpp %LIBS% || goto failed)

:built
if not exist ggimage.exe goto failed
if not defined PARTS goto ship
rem reference images from the libraries inside Blender, made once. The word samples makes them again
if not "%PARTS:samples=%"=="%PARTS%" if exist obj\ref rmdir /s /q obj\ref
set "BLENDER=%ProgramFiles%\Blender Foundation\Blender 5.3\blender.exe"
if not exist obj\ref\done.txt if exist "%BLENDER%" "%BLENDER%" -b --factory-startup -t 4 -P tests\make_samples.py -- obj\ref
if not exist test_results mkdir test_results
if exist obj\ref\done.txt type obj\ref\done.txt
del /q test_results\test.log 2>nul
start "" /b /wait /low obj\ggimage_test.exe "%PARTS%"
if errorlevel 1 echo THE SELF TEST REPORTED A FAILURE
type test_results\test.log
if not exist obj\ggimage_asan.exe goto ship
if "%PARTS:asan=%"=="%PARTS%" goto ship
start "" /b /wait /low obj\ggimage_asan.exe "formats damage long"
if errorlevel 1 echo THE MEMORY CHECK REPORTED A FAILURE
type test_results\test.log

:ship
copy /y ggimage.exe ggimage_prebuilt.exe >nul || goto failed
for %%s in (ggimage_prebuilt.exe) do echo PREBUILT SIZE %%~zs bytes

rem ---- Linux. If this fails, the old ggimage_linux stays
set "ZIGDIR=obj\zig"
if not exist obj\zig\zig.exe if exist ..\ggcrop\obj\zig\zig.exe set "ZIGDIR=..\ggcrop\obj\zig"
if not exist %ZIGDIR%\zig.exe powershell -NoProfile -ExecutionPolicy Bypass -File tools\get_zig.ps1
if not exist %ZIGDIR%\zig.exe goto nolinux
set "ZIG_GLOBAL_CACHE_DIR=%CD%\obj\zigcache"
set "ZIG_LOCAL_CACHE_DIR=%CD%\obj\zigcache"
set "ZIG=%ZIGDIR%\zig.exe c++ -std=c++17 -O2 -Wall -Isrc"
%ZIG% -target x86_64-linux-musl -static -s -o obj/ggimage_linux src/main.cpp || goto nolinux
copy /y obj\ggimage_linux ggimage_linux >nul || goto nolinux
for %%s in (ggimage_linux) do echo LINUX SIZE %%~zs bytes
if not defined PARTS goto done
if "%PARTS:linux=%"=="%PARTS%" goto done
%ZIG% -Wno-format-security -Wno-unused-function -target x86_64-linux-musl -static -o obj/ggimage_test_linux tests/test.cpp || goto nolinux
rem what build.sh does on a normal distribution should compile too
%ZIG% -target x86_64-linux-gnu -pthread -o obj/ggimage_glibc src/main.cpp || goto nolinux
set "IP="
if not exist obj\xvfb\ready for /f %%a in ('powershell -NoProfile -Command "([Net.Dns]::GetHostAddresses('archive.ubuntu.com') | Where-Object AddressFamily -eq InterNetwork)[0].IPAddressToString"') do set "IP=%%a"
start "" /b /wait /low wsl -e sh tools/linux_test.sh %IP%
goto done

:nolinux
echo THE LINUX VERSION WAS NOT BUILT, ggimage_linux is the old one

:done
echo BUILD OK
exit /b 0

:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1

:failed
echo BUILD FAILED
exit /b 1
