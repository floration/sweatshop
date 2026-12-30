@echo off
rem Builds shiny.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem Khronos' Vulkan headers are vendored in vkheaders\ (the first build copies them from a sibling game when missing)
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\claudette\vkheaders xcopy /e /i /q /y ..\claudette\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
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
if not exist obj mkdir obj
rem Developer only: pictures of proposed UI themes (tools\themes.cpp), when obj\themes exists. The game itself is not touched or built then.
if exist obj\themes (
  cl /nologo /std:c++17 /O2 /fp:fast /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /utf-8 /D_CRT_SECURE_NO_WARNINGS /Foobj\ /Feobj\themes_tool.exe tools\themes.cpp /link user32.lib gdi32.lib gdiplus.lib || (echo THEMES FAILED & exit /b 1)
  obj\themes_tool.exe || (echo THEMES FAILED & exit /b 1)
  del obj\themes
  echo THEMES OK
  exit /b 0
)
rem Developer only: writes the lettering of the UI themes into src\fonts.inc again, when obj\fonts exists. Goes on to build the game.
if exist obj\fonts (
  cl /nologo /std:c++17 /O2 /EHsc /W3 /wd4244 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Foobj\ /Feobj\fonts_tool.exe tools\bakefonts.cpp /link user32.lib gdi32.lib || (echo FONTS FAILED & exit /b 1)
  obj\fonts_tool.exe || (echo FONTS FAILED & exit /b 1)
  del obj\fonts
)
echo Building with Visual C++
call :unlock shiny.exe
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Feshiny.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib advapi32.lib ws2_32.lib ole32.lib winhttp.lib crypt32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
if not exist obj mkdir obj
call :unlock shiny.exe
g++ -std=c++17 -O2 -static -mwindows -pthread -Ivkheaders -o shiny.exe src/main.cpp -lwinmm -lgdi32 -luser32 -ladvapi32 -lws2_32 -lole32 -lwinhttp -lcrypt32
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
call :unlock shiny_prebuilt.exe
copy /y shiny.exe shiny_prebuilt.exe >nul || (echo BUILD FAILED: could not copy shiny_prebuilt.exe & exit /b 1)
rem Developer only: the search for a cut (src\design.h), when obj\design exists. Runs once, then removes its flag.
if exist obj\design (
  .\shiny.exe --design
  del obj\design
  type test_results\design.txt
)
rem Developer only: do hollows help, and can a hollow stone beat Wildfire? When obj\hollow exists. Also runs once.
if exist obj\hollow (
  .\shiny.exe --hollow
  del obj\hollow
  type test_results\hollow.txt
)
rem Developer self-test: only runs when obj\autotest exists (obj\ is never committed). In a hidden window, a bot works every
rem tool through the real input path, plays whole commissions, and renders screenshots into test_results\.
if exist obj\autotest (
  if not exist test_results mkdir test_results
  .\shiny.exe --shots
  type test_results\log.txt
)
for %%f in (shiny_prebuilt.exe) do echo PREBUILT SIZE %%~zf bytes
echo BUILD OK
exit /b 0
