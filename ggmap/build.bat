@echo off
rem Builds ggmap.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
if not exist src\base.h if exist ..\ggtexture\src\base.h copy /y ..\ggtexture\src\base.h src\base.h >nul
if not exist assets mkdir assets
if not exist assets\determination.ttf if exist ..\mindfuck-sp\assets\determination.ttf copy /y ..\mindfuck-sp\assets\determination.ttf assets\determination.ttf >nul
if not exist src\font_determination.inc powershell -NoProfile -Command "[IO.File]::WriteAllText('src\font_determination.inc', ([IO.File]::ReadAllBytes('assets\determination.ttf') -join ','))"
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.0 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
:compiler
if not exist src\spv\world.frag.inc (echo BUILD FAILED: no compiled shaders and no glslc found & exit /b 1)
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
call :unlock ggmap.exe
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /utf-8 /wd4244 /wd4305 /wd4267 /wd4838 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Isrc /Foobj\ /Feggmap.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib comdlg32.lib ole32.lib windowscodecs.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
call :unlock ggmap.exe
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -Isrc -o ggmap.exe src/main.cpp -lgdi32 -luser32 -lshell32 -lcomdlg32 -lole32 -lwindowscodecs -luuid
goto done
:unlock
rem a running copy keeps its exe locked, but Windows still lets it be renamed
if not exist "%~1" exit /b 0
del /q "%~1" >nul 2>nul
if exist "%~1" move /y "%~1" "obj\%~n1.running%RANDOM%.exe" >nul 2>nul
exit /b 0
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
if not exist ggmap.exe (echo BUILD FAILED: no ggmap.exe & exit /b 1)
rem Developer self test: only when obj\autotest exists (obj\ is never committed). No visible window; pictures and a log go to test_results\.
if not exist obj\autotest goto ship
start "" /wait /low ggmap.exe --test
if errorlevel 1 echo THE SELF TEST REPORTED A FAILURE
if exist test_results\test.log type test_results\test.log
rem Cocaine Diesel's own compiler, if a copy of the game is around: both have to make the same map out of the same text
set "CDG=..\leftovers\cocainediesel"
if not exist "%CDG%\dieselmap.exe" goto window
for %%m in (relay switchyard) do if exist "%CDG%\base\maps\%%m.map" copy /y "%CDG%\base\maps\%%m.map" test_results\%%m_official.map >nul
for %%m in (cd relay switchyard) do if exist test_results\%%m_official.map (
  if exist test_results\%%m_official.cdmap del /q test_results\%%m_official.cdmap
  "%CDG%\dieselmap.exe" test_results\%%m_official.map <nul
)
start "" /wait /low ggmap.exe --cdcheck
if errorlevel 1 echo THE COCAINE DIESEL CHECK REPORTED A FAILURE
if exist test_results\cdcheck.log type test_results\cdcheck.log
:window
start "" /wait /low ggmap.exe --wintest
if errorlevel 1 echo THE WINDOW TEST REPORTED A FAILURE
if exist test_results\window.log type test_results\window.log
:ship
call :unlock ggmap_prebuilt.exe
copy /y ggmap.exe ggmap_prebuilt.exe >nul || (echo BUILD FAILED: could not copy ggmap_prebuilt.exe & exit /b 1)
for %%s in (ggmap_prebuilt.exe) do echo PREBUILT SIZE %%~zs bytes
echo BUILD OK
exit /b 0
