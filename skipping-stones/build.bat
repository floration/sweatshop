@echo off
rem Builds skipping-stones.exe with whatever C++ compiler this PC has: Visual Studio or its Build Tools first, then g++.
rem If the Vulkan SDK's glslc is installed the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj
rem Copies of what is shared with the other projects are kept in this folder; the first build fetches them.
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist src\base.h if exist ..\breakit\src\base.h copy /y ..\breakit\src\base.h src\ >nul
if not exist ggs\grow.h if exist ..\operand\ggs\grow.h xcopy /e /i /q /y ..\operand\ggs ggs >nul
if not exist universebox_src\src\config.cpp if exist ..\operand\universebox_src xcopy /e /i /q /y ..\operand\universebox_src universebox_src >nul
for %%s in (full.vert ui.vert envfilter.frag ao.frag) do if not exist shaders\%%s if exist ..\breakit\shaders\%%s copy /y ..\breakit\shaders\%%s shaders\ >nul
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if exist obj\throwtest goto compiler
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
set "BAD="
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -Ishaders -o "src\spv\%%~nxf.inc" "%%f" || set BAD=1
)
if defined BAD goto shaderfail
:compiler
set "CLF=/nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /wd4838 /wd4005 /bigobj /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /D_WIN32_WINNT=0x0A00 /Ivkheaders /Isrc"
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
rem Developer check: with obj\throwtest present only the physics is built and thousands of stones are thrown. The file is used up by it.
if exist obj\throwtest (
  move /y obj\throwtest obj\physics >nul
  cl %CLF% /fp:fast /Foobj\ /Feobj\phystest.exe src\phystest.cpp /link /SUBSYSTEM:CONSOLE user32.lib || goto fail
  obj\phystest.exe
  echo PHYSICS ONLY, the game was not built
  exit /b 0
)
call :unlock skipping-stones.exe
rem ggscapes and UniverseBox do not change, so they are compiled once
if not exist obj\ubxsky.obj cl %CLF% /Iggs /Iuniversebox_src\include /c /Foobj\ ggs\ubxsky.cpp || goto fail
if not exist obj\garden.obj cl %CLF% /Iggs /Iuniversebox_src\include /c /Foobj\ src\garden.cpp || goto fail
cl %CLF% /fp:fast /Foobj\ /Feskipping-stones.exe src\main.cpp obj\ubxsky.obj obj\garden.obj /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib advapi32.lib ole32.lib mfuuid.lib || goto fail
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
call :unlock skipping-stones.exe
g++ -std=c++17 -O2 -msse4.1 -static -mwindows -pthread -DNOMINMAX -D_WIN32_WINNT=0x0A00 -Ivkheaders -Isrc -Iggs -Iuniversebox_src/include -o skipping-stones.exe src/main.cpp src/garden.cpp ggs/ubxsky.cpp -lwinmm -lgdi32 -luser32 -ladvapi32 -lole32 -lmfuuid || goto fail
goto done
:unlock
rem A running game keeps its exe locked, but Windows still lets it be renamed: move it aside so the build can write a new one.
if not exist "%~1" exit /b 0
2>nul (>>"%~1" call ) && exit /b 0
move /y "%~1" "obj\%~n1.running%RANDOM%.exe" >nul 2>nul
exit /b 0
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:fail
echo BUILD FAILED
exit /b 1
:done
call :unlock skipping-stones_prebuilt.exe
copy /y skipping-stones.exe skipping-stones_prebuilt.exe >nul || (echo BUILD FAILED: could not copy skipping-stones_prebuilt.exe & exit /b 1)
rem Developer check: when obj\autotest exists (never committed) the game plays itself in a hidden window at low priority and leaves
rem pictures and a log in test_results\.
if exist obj\autotest (
  if not exist test_results mkdir test_results
  for /f "usebackq delims=" %%p in ("obj\autotest") do start "" /wait /b /low skipping-stones.exe --test %%p
  type test_results\log.txt
)
for %%f in (skipping-stones_prebuilt.exe) do echo PREBUILT SIZE %%~zf bytes
echo BUILD OK
exit /b 0
