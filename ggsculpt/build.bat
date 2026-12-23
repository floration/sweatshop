@echo off
rem Builds ggsculpt.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem With the self-test on, everything runs at the lowest priority on 10 threads at most, so the PC stays usable meanwhile
if exist obj\autotest if not defined GG_EASY (
  set GG_EASY=1
  start "" /b /wait /low /affinity 3FF cmd /c .\build.bat
  goto :eof
)
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
set "BAD="
for %%f in (shaders\*.vert shaders\*.frag shaders\*.comp) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || set BAD=1
)
if defined BAD goto shaderfail
:compiler
if not exist src\spv\trace.comp.inc (echo BUILD FAILED: no compiled shaders and no glslc found & exit /b 1)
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
call :unlock ggsculpt.exe
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /wd4838 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /D_WIN32_WINNT=0x0A00 /Ivkheaders /Foobj\ /Feggsculpt.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib comdlg32.lib shell32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
if not exist obj mkdir obj
call :unlock ggsculpt.exe
g++ -std=c++17 -O2 -static -mwindows -DNOMINMAX -D_WIN32_WINNT=0x0A00 -Ivkheaders -o ggsculpt.exe src/main.cpp -lgdi32 -luser32 -lcomdlg32 -lshell32
goto done
:unlock
rem A running copy keeps its exe locked, but Windows still lets it be renamed: move it into obj\ so the build can write a new one.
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
rem Developer self-test: only when obj\autotest exists (obj\ is never committed). It runs without showing a window. The words in
rem that file say what to do: "tools", "ui", "shots" with the numbers of the examples. Pictures and a log land in test_results\.
if not exist obj\autotest goto ship
set "WHAT="
set /p WHAT=<obj\autotest
start "" /wait ggsculpt.exe --test %WHAT%
if errorlevel 1 echo THE SELF-TEST REPORTED A FAILURE
type test_results\ggsculpt.log
:ship
call :unlock ggsculpt_prebuilt.exe
copy /y ggsculpt.exe ggsculpt_prebuilt.exe >nul || (echo BUILD FAILED: could not copy ggsculpt_prebuilt.exe & exit /b 1)
for %%s in (ggsculpt_prebuilt.exe) do echo PREBUILT SIZE %%~zs bytes
echo BUILD OK
exit /b 0
