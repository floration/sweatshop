@echo off
rem Builds ggscapes.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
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
rem UniverseBox works the physical skies out; a copy of its core is kept in here
if not exist universebox_src\src\config.cpp if exist ..\spak\universebox_src\src\config.cpp (
  xcopy /e /i /q /y ..\spak\universebox_src\include universebox_src\include >nul
  if not exist universebox_src\src mkdir universebox_src\src
  copy /y ..\spak\universebox_src\src\config.cpp universebox_src\src\config.cpp >nul
  copy /y ..\spak\universebox_src\README.md universebox_src\README.md >nul
)
if not exist universebox_src\src\config.cpp (echo BUILD FAILED: universebox_src missing & exit /b 1)
if not exist obj mkdir obj
if not exist obj\test mkdir obj\test
rem Big files the last self-test wrote; the next one writes them again
if exist obj\autotest del /q obj\test_results\*.glb >nul 2>nul
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
set "BAD="
rem No -O: it copies every function to wherever it is called, which made the ground shader alone 4 MB. The driver does that itself.
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || set BAD=1
)
if defined BAD (echo BUILD FAILED: shader did not compile & exit /b 1)
:compiler
if not exist src\spv\ui.frag.inc (echo BUILD FAILED: no compiled shaders and no glslc found & exit /b 1)
rem For the self-test: the game's own generator as it was committed, to compare with
set "ORIG="
if not exist obj\autotest goto findcl
if not exist obj\orig mkdir obj\orig
git show 73d143fd:hangtown/src/land.h > obj\orig\land.h 2>nul && git show 73d143fd:hangtown/src/dress.h > obj\orig\dress.h 2>nul && set "ORIG=/DHAVE_ORIG"
:findcl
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
call :unlock ggscapes.exe
set "CLF=/nologo /std:c++17 /O2 /bigobj /cgthreads2 /Gw /GR- /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /wd4838 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /D_WIN32_WINNT=0x0A00 /Ivkheaders /Isrc /Iuniversebox_src\include"
set "LIBS=/link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib ole32.lib windowscodecs.lib ws2_32.lib winhttp.lib crypt32.lib"
rem tools\pack.cpp squeezes the shaders together. With obj\repack it also makes src\earthdata.inc again, out of the maps in obj\earthsrc
if not exist obj\pack mkdir obj\pack
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4267 /wd4996 /DNOMINMAX /D_WIN32_WINNT=0x0A00 /Foobj\pack\ /Feobj\pack.exe tools\pack.cpp /link ole32.lib oleaut32.lib windowscodecs.lib
if errorlevel 1 (echo BUILD FAILED: tools\pack.cpp & exit /b 1)
call :pack || exit /b 1
if not defined ORIG goto ship1
rem The tester is a build of its own; one left over from a stopped turn still holds its exe
taskkill /f /im ggscapes_test.exe >nul 2>nul
set "TOBJ=obj\test"
if exist obj\test\main.obj 2>nul (>>obj\test\main.obj call ) || set "TOBJ=obj\test2"
rem Other builds may be using up the memory at the same time: wait for up to 4 minutes until there are 5 GB to be had
powershell -NoProfile -Command "for ($i = 0; $i -lt 24; $i++) { $m = [math]::Round((Get-CimInstance Win32_OperatingSystem).FreeVirtualMemory / 1MB, 1); if ($m -ge 5) { break }; if ($i -eq 0) { Get-Process | Sort-Object PagedMemorySize64 -Descending | Select-Object -First 6 | ForEach-Object { $_.ProcessName + ' ' + [math]::Round($_.PagedMemorySize64 / 1GB, 1) + ' GB' } }; Start-Sleep 10 }; 'Memory to be had: ' + $m + ' GB'"
if not exist %TOBJ% mkdir %TOBJ%
echo Test objects go to %TOBJ%
cl %CLF% %ORIG% /Fo%TOBJ%\ /Feobj\ggscapes_test.exe src\main.cpp src\ubxsky.cpp src\earth.cpp src\wire.cpp %LIBS% /MAP:obj\test.map
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
call :test
:ship1
cl %CLF% /Foobj\ /Feggscapes.exe src\main.cpp src\ubxsky.cpp src\earth.cpp src\wire.cpp %LIBS%
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
call :unlock ggscapes.exe
g++ -std=c++17 -O2 -static -DNOMINMAX -D_WIN32_WINNT=0x0A00 -o obj/pack.exe tools/pack.cpp -lole32 -loleaut32 -lwindowscodecs -luuid || (echo BUILD FAILED: tools\pack.cpp & exit /b 1)
call :pack || exit /b 1
g++ -std=c++17 -O2 -static -mwindows -Wa,-mbig-obj -DNOMINMAX -D_WIN32_WINNT=0x0A00 -Ivkheaders -Isrc -Iuniversebox_src/include -o ggscapes.exe src/main.cpp src/ubxsky.cpp src/earth.cpp src/wire.cpp -lgdi32 -luser32 -lshell32 -lole32 -lwindowscodecs -lws2_32 -lwinhttp -lcrypt32 -luuid
goto done
:pack
if exist obj\repack (
  obj\pack.exe earth obj\earthsrc src\earthdata.inc || (echo BUILD FAILED: the maps of the Earth & exit /b 1)
  del /q obj\repack
)
if exist obj\refine del /q src\earthfine.inc obj\refine
if not exist src\earthfine.inc if exist obj\earthsrc obj\pack.exe fine obj\earthsrc src\earthfine.inc
if not exist src\earthfine.inc (echo BUILD FAILED: src\earthfine.inc is missing & exit /b 1)
obj\pack.exe shaders src\spv\packed.inc || (echo BUILD FAILED: the shaders were not packed & exit /b 1)
exit /b 0
:test
rem Developer self-test: only when obj\autotest exists (obj\ is never committed). It runs without showing a window. The words in
rem that file say what to do: check lands street layouts objects skies ui files, and "all" for more of each.
set "WHAT="
set /p WHAT=<obj\autotest
if not exist obj\test_results mkdir obj\test_results
start "" /wait obj\ggscapes_test.exe --test %WHAT%
if not "%ERRORLEVEL%"=="0" echo THE SELF-TEST REPORTED A FAILURE: %ERRORLEVEL%
type obj\test_results\ggscapes.log
exit /b 0
:unlock
rem A running copy keeps its exe locked, but Windows still lets it be renamed: move it into obj\ so the build can write a new one.
if not exist "%~1" exit /b 0
2>nul (>>"%~1" call ) && exit /b 0
set /a "N=%RANDOM%"
move /y "%~1" "obj\%~n1.running%N%.exe" >nul 2>nul
exit /b 0
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
if exist obj\autotest if not defined ORIG copy /y ggscapes.exe obj\ggscapes_test.exe >nul && call :test
call :unlock ggscapes_prebuilt.exe
copy /y ggscapes.exe ggscapes_prebuilt.exe >nul || (echo BUILD FAILED: could not copy ggscapes_prebuilt.exe & exit /b 1)
for %%s in (ggscapes_prebuilt.exe) do echo PREBUILT SIZE %%~zs bytes
echo BUILD OK
exit /b 0
