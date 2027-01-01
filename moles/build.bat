@echo off
rem Builds moles.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj
if not exist src\spv mkdir src\spv
if not exist shaders mkdir shaders
if not exist assets mkdir assets
rem Shared pieces come from the sibling projects when they are missing; all of them are committed here
if not exist vkheaders\vulkan\vulkan_core.h xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist src\vk.h copy /y ..\nooper\src\vk.h src\vk.h >nul
if not exist src\base.h copy /y ..\nooper\src\base.h src\base.h >nul
if not exist shaders\blit.vert copy /y ..\nooper\shaders\blit.* shaders\ >nul
if not exist src\spv\blit.vert.inc copy /y ..\nooper\src\spv\blit.* src\spv\ >nul
rem The font is Unbalanced (from goochie), baked into the exe
if not exist assets\unbalanced.ttf copy /y uploads\Unbalanced.ttf assets\unbalanced.ttf >nul
if not exist src\font_unbalanced.inc powershell -NoProfile -Command "[IO.File]::WriteAllText('src\font_unbalanced.inc', ([IO.File]::ReadAllBytes('assets\unbalanced.ttf') -join ','))"
rem The skull spider theme has its own font: Double Homicide (from goochie)
if not exist assets\doublehomicide.ttf copy /y uploads\DoubleHomicide.ttf assets\doublehomicide.ttf >nul
if not exist src\font_doublehomicide.inc powershell -NoProfile -Command "[IO.File]::WriteAllText('src\font_doublehomicide.inc', ([IO.File]::ReadAllBytes('assets\doublehomicide.ttf') -join ','))"
if exist assets\determination.ttf del assets\determination.ttf
if exist src\font_determination.inc del src\font_determination.inc
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.0 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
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
call :unlock moles.exe
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Femoles.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
call :unlock moles.exe
g++ -std=c++17 -O2 -mpopcnt -static -mwindows -Ivkheaders -o moles.exe src/main.cpp -lwinmm -lgdi32 -luser32 -lws2_32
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
rem Developer self-test: only when obj\autotest exists (obj\ is never committed). Checks the bitmap operations against a
rem slow per-pixel version, plays whole CPU matches without a window and saves pictures to test_results\.
if not exist obj\autotest goto ship
if not exist test_results mkdir test_results
.\moles.exe --test
if errorlevel 1 (type test_results\log.txt & echo BUILD FAILED: self test & exit /b 1)
type test_results\log.txt
:ship
call :unlock moles_prebuilt.exe
copy /y moles.exe moles_prebuilt.exe >nul || (echo BUILD FAILED: could not copy moles_prebuilt.exe & exit /b 1)
echo BUILD OK
exit /b 0
