@echo off
rem Builds balloonsurplus.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem Khronos' Vulkan headers are vendored in vkheaders\ (the first build copies them from a sibling game when missing)
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
:compiler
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
call :unlock balloonsurplus.exe
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /wd4838 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Feballoonsurplus.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
if not exist obj mkdir obj
call :unlock balloonsurplus.exe
g++ -std=c++17 -O2 -static -mwindows -Wno-narrowing -Ivkheaders -o balloonsurplus.exe src/main.cpp -lwinmm -lgdi32 -luser32
goto done
:unlock
rem A running game keeps its exe locked, but Windows still lets it be renamed: move it into obj\ so the build can write a new one.
if not exist "%~1" exit /b 0
2>nul (>>"%~1" call ) && exit /b 0
set /a "N=%RANDOM%"
move /y "%~1" "obj\%~n1.running%N%.exe" >nul 2>nul
exit /b 0
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
call :unlock balloonsurplus_prebuilt.exe
copy /y balloonsurplus.exe balloonsurplus_prebuilt.exe >nul || (echo BUILD FAILED: could not copy balloonsurplus_prebuilt.exe & exit /b 1)
for %%s in (balloonsurplus_prebuilt.exe) do echo PREBUILT SIZE %%~zs
rem The game was called Grim Troop, Pop Troop and Timmy before: clear out the exes built under those names. Saves are left alone.
for %%s in (timmy.exe timmy_prebuilt.exe poptroop.exe poptroop_prebuilt.exe grimtroop.exe grimtroop_prebuilt.exe) do if exist %%s del /q %%s
rem Developer self-test: only when obj\autotest.txt exists (obj\ is never committed). It holds the tests to run: shots, sound, balance.
if not exist obj\autotest.txt goto ok
rem Joined with + they run at the same time, for example shots0+shots1+sound0+balance. The parts are shots0-3, sound0-6 and balance.
if exist test_results\log_*.txt del /q test_results\log_*.txt
echo Self-tests start at %TIME%
for /f "delims=" %%t in (obj\autotest.txt) do (
  echo Running %%t
  start /wait "" balloonsurplus.exe --test %%t
)
echo Self-tests ended at %TIME%
findstr /c:"done in" /c:"FATAL" test_results\log_*.txt
findstr /c:"STUCK" /c:"no result" test_results\balance.txt
if exist test_results\summary.txt type test_results\summary.txt
:ok
echo BUILD OK
exit /b 0
