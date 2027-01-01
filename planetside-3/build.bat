@echo off
rem Builds lastascent.exe with whatever C++ compiler this PC has: Visual Studio or its Build Tools first, then g++.
rem If the Vulkan SDK's glslc is installed the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj
if not exist src mkdir src
if not exist shaders mkdir shaders
rem Shared pieces of this repository's own engine; copied once, then they belong to this project.
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
for %%f in (mold.h audio.h render.h) do if not exist src\%%f if exist ..\operand\src\%%f copy /y ..\operand\src\%%f src\ >nul
if not exist microhrtf mkdir microhrtf
for %%f in (README.md nanohrtf.h nanohrtf.cpp nanohrtf_core.inl nanohrtf_data_44100Hz.h) do if not exist microhrtf\%%f if exist ..\hearsay\microhrtf\%%f copy /y ..\hearsay\microhrtf\%%f microhrtf\ >nul
if not exist src\base.h if exist ..\zonkers\src\base.h copy /y ..\zonkers\src\base.h src\ >nul
for %%f in (full.vert fx.vert fx.frag ui.vert ui.frag post.frag smooth.frag) do if not exist shaders\%%f if exist ..\operand\shaders\%%f copy /y ..\operand\shaders\%%f shaders\ >nul
if not exist assets\Hardpoint-Bold.ttf if exist ..\fonts\ttf\01-action (
  mkdir assets 2>nul
  for %%f in (Hardpoint-Bold Hardpoint-Regular) do copy /y ..\fonts\ttf\01-action\%%f.ttf assets\ >nul
  copy /y ..\fonts\ttf\02-adventure\Tidepool-Bold.ttf assets\ >nul
)
if not exist src\main.cpp (
  echo Imported, no main.cpp yet
  exit /b 0
)
rem The models and their textures are made in Blender (tools\*.py) and kept in assets\models.pak, so nobody needs Blender to build.
rem Only when models.req exists (never committed) are they made again: one line for each run, for example "rifles" or "pack".
rem With models.only next to it nothing else is built.
rem models.wait: first wait (at most 9 minutes) for Blender runs that are still busy, and stop there if they need longer.
if exist models.wait (
  del /q models.wait
  powershell -NoProfile -Command "$t = Get-Date; while (Get-Process blender -ErrorAction SilentlyContinue) { if (((Get-Date) - $t).TotalSeconds -gt 540) { exit 1 }; Start-Sleep -Seconds 2 }; exit 0" || (echo STILL BAKING & exit /b 0)
)
set "RUN=obj\models_%RANDOM%.run"
set "ONLY="
if exist models.only set "ONLY=1"
if exist models.only del /q models.only
if exist models.req (
  move /y models.req "%RUN%" >nul
  powershell -NoProfile -Command "$b = Get-ChildItem 'C:\Program Files\Blender Foundation\*\blender.exe' | Select-Object -Last 1; if (-not $b) { 'NO BLENDER'; exit }; $run = @(); foreach ($n in (Get-Content '%RUN%')) { $n = $n.Trim(); if (-not $n) { continue }; if ($n -eq 'pack') { foreach ($p in $run) { $p.WaitForExit() } }; while (@($run | Where-Object { -not $_.HasExited }).Count -ge 6) { Start-Sleep -Milliseconds 300 }; $l = 'obj\make_' + ($n -replace '\W', '_'); $p = Start-Process -FilePath $b.FullName -ArgumentList ('-b --python-exit-code 1 -P tools\make.py -- ' + $n) -PassThru -WindowStyle Hidden -RedirectStandardOutput ($l + '.log') -RedirectStandardError ($l + '.err'); $null = $p.Handle; $p.PriorityClass = 'Idle'; $run += $p }; foreach ($p in $run) { $p.WaitForExit(); if ($p.ExitCode -ne 0) { 'MODEL FAILED ' + $p.ExitCode } }; foreach ($n in (Get-Content '%RUN%')) { $n = $n.Trim(); if ($n) { $l = 'obj\make_' + ($n -replace '\W', '_'); '---- ' + $n; Get-Content ($l + '.log') | Where-Object { $_ -match 'KIT|Error|error' }; Get-Content ($l + '.err') | Select-Object -Last 14 } }"
  if defined ONLY exit /b 0
)
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
set "BAD="
for %%f in (shaders\*.vert shaders\*.frag shaders\*.comp) do (
  "%GLSLC%" --target-env=vulkan1.3 -mfmt=c -Ishaders -o src\spv\%%~nxf.inc %%f || set BAD=1
)
if defined BAD goto shaderfail
:compiler
set "CLF=/nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /wd4838 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /D_WIN32_WINNT=0x0A00 /Ivkheaders /Isrc"
where cl >nul 2>nul && goto msvc
set "VSI=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
if not exist "%VSI%\vswhere.exe" goto gcc
set "VS="
for /f "usebackq delims=" %%i in (`"%VSI%\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS goto gcc
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
where cl >nul 2>nul || goto gcc
:msvc
rem Land, trees and houses come from ggscapes next door, by way of tools\scapes.cpp, and are kept in assets\scapes.pak. Only when
rem scapes.req exists (never committed) is that made again; its first line is "look" or "bake". With scapes.only nothing else is built.
if exist scapes.req (
  set /p SCAPE=<scapes.req
  del /q scapes.req
  if not exist obj\scapes mkdir obj\scapes
  if not exist shots mkdir shots
  cl /nologo /std:c++17 /O2 /bigobj /GR- /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /wd4838 /wd4505 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /D_WIN32_WINNT=0x0A00 /Foobj\scapes\ /Feobj\scapes.exe tools\scapes.cpp /link user32.lib cabinet.lib || goto fail
  call :scape
)
if exist scapes.only (del /q scapes.only & echo ONLY THE SCAPES & exit /b 0)
echo Building with Visual C++
call :unlock lastascent.exe
rc /nologo /fo obj\lastascent.res src\lastascent.rc >nul || goto fail
cl %CLF% /bigobj /Foobj\ /Felastascent.exe src\main.cpp src\ears.cpp obj\lastascent.res /link /SUBSYSTEM:WINDOWS /STACK:8388608 user32.lib gdi32.lib winmm.lib advapi32.lib ole32.lib windowscodecs.lib cabinet.lib || goto fail
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
call :unlock lastascent.exe
windres -o obj\lastascent.res.o src\lastascent.rc || goto fail
g++ -std=c++17 -O2 -static -mwindows -Wl,--stack,8388608 -DNOMINMAX -D_WIN32_WINNT=0x0A00 -Ivkheaders -Isrc -o lastascent.exe src/main.cpp src/ears.cpp obj/lastascent.res.o -lwinmm -lgdi32 -luser32 -ladvapi32 -lole32 -lwindowscodecs -luuid -lcabinet || goto fail
goto done
:scape
obj\scapes.exe %SCAPE%
if errorlevel 1 echo SCAPES FAILED
exit /b 0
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
call :unlock lastascent_prebuilt.exe
copy /y lastascent.exe lastascent_prebuilt.exe >nul || (echo BUILD FAILED: could not copy lastascent_prebuilt.exe & exit /b 1)
rem the game was called LOW WATER until 2027: what that build left behind
for %%f in (lowwater.exe lowwater_prebuilt.exe) do if exist %%f (call :unlock %%f & del /q %%f 2>nul)
for %%f in (src\lowwater.rc shaders\water.frag src\spv\water.frag.inc) do if exist %%f del /q %%f
rem Developer checks: only when test.req exists (never committed). Each line is one part, for example "war 600" or "shots".
rem Everything runs without a window, sound or input, at idle priority on at most half the threads, because people use this PC.
if exist test.req (
  if not exist shots mkdir shots
  del /q obj\test_*.log 2>nul
  powershell -NoProfile -Command "$me = [Diagnostics.Process]::GetCurrentProcess(); $me.PriorityClass = 'Idle'; $half = [Math]::Max(1, [int]([Environment]::ProcessorCount / 2)); $me.ProcessorAffinity = [IntPtr][long]([Math]::Pow(2, $half) - 1); $run = @(); foreach ($n in (Get-Content test.req)) { $n = $n.Trim(); if ($n) { while (@($run | Where-Object { -not $_.HasExited }).Count -ge 4) { Start-Sleep -Milliseconds 200 }; $p = Start-Process -FilePath .\lastascent.exe -ArgumentList ('--' + $n) -PassThru; $null = $p.Handle; $run += $p } }; foreach ($p in $run) { if (-not $p.WaitForExit(400000)) { $p.Kill(); 'TEST HUNG' } elseif ($p.ExitCode -ne 0) { 'TEST exit code ' + $p.ExitCode } }"
  for %%l in (obj\test_*.log) do echo ---- %%~nl & findstr /v /c:" triangles" /c:"font: " /c:"gpu: " /c:"pak: " %%l
  del /q obj\test_*.log test.req 2>nul
)
for %%s in (lastascent_prebuilt.exe) do echo PREBUILT SIZE %%~zs bytes
echo BUILD OK
exit /b 0
