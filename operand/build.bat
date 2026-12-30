@echo off
rem Builds operand.exe with whatever C++ compiler this PC has: Visual Studio or its Build Tools first, then g++.
rem If the Vulkan SDK's glslc is installed the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj
del /q src\*.tmp 2>nul
rem A new round of tests replaces the pictures of the last one: they add up, and disks fill.
if exist test.req del /q shots\*.png 2>nul
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
rem ggscapes makes the land, the plants and the skies: a copy of the parts that are needed is kept in ggs\ and universebox_src\
if not exist ggs\growfloras.inc if exist ..\ggscapes\src\grow.h (
  mkdir ggs 2>nul
  for %%f in (base.h scape.h orbs.h ubxsky.h ubxsky.cpp grounds.h brycegen.h plants.h) do copy /y ..\ggscapes\src\%%f ggs\ >nul
  copy /y ..\ggscapes\src\grow*.h ggs\ >nul
  copy /y ..\ggscapes\src\grow*.inc ggs\ >nul
  xcopy /e /i /q /y ..\ggscapes\universebox_src\include universebox_src\include >nul
  mkdir universebox_src\src 2>nul
  copy /y ..\ggscapes\universebox_src\src\config.cpp universebox_src\src\ >nul
  copy /y ..\ggscapes\universebox_src\README.md universebox_src\ >nul
)
if not exist assets\Warroom-Bold.ttf if exist ..\fonts\ttf\12-strategy (
  mkdir assets 2>nul
  for %%f in (Warroom-Bold Tactician-Bold Tactician-Regular) do copy /y ..\fonts\ttf\12-strategy\%%f.ttf assets\ >nul
)
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
set "BAD="
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -mfmt=c -Ishaders -o src\spv\%%~nxf.inc %%f || set BAD=1
)
if defined BAD goto shaderfail
:compiler
set "CLF=/nologo /std:c++17 /O2 /MT /MP2 /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /wd4838 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /D_WIN32_WINNT=0x0A00 /Ivkheaders /Iggs /Isrc /Iuniversebox_src\include"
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
call :unlock operand.exe
if not exist obj\ubxsky.obj cl %CLF% /c /Foobj\ ggs\ubxsky.cpp || goto fail
rc /nologo /fo obj\operand.res src\operand.rc >nul || goto fail
cl %CLF% /Foobj\ /Feoperand.exe src\main.cpp obj\ubxsky.obj obj\operand.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib advapi32.lib ws2_32.lib ole32.lib oleaut32.lib || goto fail
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
call :unlock operand.exe
windres -o obj\operand.res.o src\operand.rc || goto fail
g++ -std=c++17 -O2 -static -mwindows -DNOMINMAX -D_WIN32_WINNT=0x0A00 -Ivkheaders -Iggs -Isrc -Iuniversebox_src/include -o operand.exe src/main.cpp ggs/ubxsky.cpp obj/operand.res.o -lwinmm -lgdi32 -luser32 -ladvapi32 -lws2_32 -lole32 -loleaut32 -luuid || goto fail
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
call :unlock operand_prebuilt.exe
copy /y operand.exe operand_prebuilt.exe >nul || (echo BUILD FAILED: could not copy operand_prebuilt.exe & exit /b 1)
rem Developer checks: only when test.req exists (never committed). Each line is one part, for example "bots 0" or "shots models".
rem Everything runs without a window, sound or input, at idle priority on at most half the threads, because people use this PC.
if exist test.req (
  if not exist shots mkdir shots
  del /q obj\test_*.log 2>nul
  powershell -NoProfile -Command "$me = [Diagnostics.Process]::GetCurrentProcess(); $me.PriorityClass = 'Idle'; $half = [Math]::Max(1, [int]([Environment]::ProcessorCount / 2)); $me.ProcessorAffinity = [IntPtr][long]([Math]::Pow(2, $half) - 1); $run = @(); foreach ($n in (Get-Content test.req)) { $n = $n.Trim(); if ($n) { while (@($run | Where-Object { -not $_.HasExited }).Count -ge 4) { Start-Sleep -Milliseconds 200 }; $p = Start-Process -FilePath .\operand.exe -ArgumentList ('--' + $n) -PassThru; $null = $p.Handle; $run += $p } }; foreach ($p in $run) { if (-not $p.WaitForExit(540000)) { $p.Kill(); 'TEST HUNG' } elseif ($p.ExitCode -ne 0) { 'TEST exit code ' + $p.ExitCode } }"
  type obj\test_*.log 2>nul
  del /q obj\test_*.log test.req 2>nul
)
for %%s in (operand_prebuilt.exe) do echo PREBUILT SIZE %%~zs bytes
echo BUILD OK
exit /b 0
