@echo off
rem Builds constructor.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem Khronos' Vulkan headers are vendored in vkheaders\ (first build copies them from a sibling game when missing)
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\mindfuck-sp\vkheaders xcopy /e /i /q /y ..\mindfuck-sp\vkheaders vkheaders >nul
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -Ishaders -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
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
call :unlock constructor.exe
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Feconstructor.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib advapi32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
if not exist obj mkdir obj
call :unlock constructor.exe
g++ -std=c++17 -O2 -static -mwindows -pthread -Ivkheaders -o constructor.exe src/main.cpp -lwinmm -lgdi32 -luser32 -ladvapi32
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
call :unlock constructor_prebuilt.exe
copy /y constructor.exe constructor_prebuilt.exe >nul || (echo BUILD FAILED: could not copy constructor_prebuilt.exe & exit /b 1)
rem Developer tests: only when obj\selftest or obj\takeshots exists (obj\ is never committed). The exe runs the parts itself,
rem independent ones side by side, and gathers what they print into obj\tests.txt. Screenshots go to obj\shots\ from windows
rem parked off the edge of the desktop (never activated, nothing is sent to the keyboard or mouse).
set "TESTS="
if exist obj\selftest set "TESTS=1"
if exist obj\takeshots set "TESTS=1"
if defined TESTS (
  start "" /low /wait constructor.exe --runtests
  echo Test results are in obj\tests.txt
)
echo BUILD OK
exit /b 0
