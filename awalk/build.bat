@echo off
rem Builds awalk.exe (HEATLINE) with whatever C++ compiler this PC has: Visual Studio or its Build Tools first, then g++.
rem If the Vulkan SDK's glslc is installed the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem Khronos' Vulkan headers are vendored in vkheaders\ (the first build copies them from a sibling game when missing)
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist src\base.h if exist ..\carland\src\base.h copy /y ..\carland\src\base.h src\base.h >nul
rem UniverseBox, which computes the skies, is vendored in universebox_src\ (the first build copies it from a sibling project when missing)
if not exist universebox_src\include\ubx\core\sky.h if exist ..\skiibal\universebox_src xcopy /e /i /q /y ..\skiibal\universebox_src universebox_src >nul
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
rem all of them at once: they don't depend on each other
powershell -NoProfile -Command "$run = @(); foreach ($f in (Get-ChildItem shaders\*.vert, shaders\*.frag)) { $p = Start-Process -FilePath $env:GLSLC -ArgumentList ('--target-env=vulkan1.3 -O -mfmt=c -Ishaders -o src\spv\' + $f.Name + '.inc shaders\' + $f.Name) -PassThru -NoNewWindow; $null = $p.Handle; $run += $p }; $bad = 0; foreach ($p in $run) { $p.WaitForExit(); if ($p.ExitCode -ne 0) { $bad = 1 } }; exit $bad" || goto shaderfail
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
call :unlock awalk.exe
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /DNOMINMAX /MP2 /Ivkheaders /Iuniversebox_src\include /Foobj\ /Feawalk.exe src\main.cpp src\skybake.cpp /link /SUBSYSTEM:WINDOWS /MAP:obj\awalk.map user32.lib gdi32.lib winmm.lib advapi32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
if not exist obj mkdir obj
call :unlock awalk.exe
g++ -std=c++17 -O2 -static -mwindows -pthread -DNOMINMAX -Ivkheaders -Iuniversebox_src/include -o awalk.exe src/main.cpp src/skybake.cpp -lwinmm -lgdi32 -luser32 -ladvapi32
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
call :unlock awalk_prebuilt.exe
copy /y awalk.exe awalk_prebuilt.exe >nul || (echo BUILD FAILED: could not copy awalk_prebuilt.exe & exit /b 1)
rem Developer self-test: only when obj\autotest exists (obj\ is never committed). Its text is the list of parts to run.
rem People use this PC meanwhile: half its threads at most, idle priority, and no more than four parts drawing at once.
rem It renders offscreen (no window, no input, no sound) into test_results\ and lets a bot play every event.
if exist obj\autotest (
  if not exist test_results mkdir test_results
  if exist test_results\log*.txt del /q test_results\log*.txt
  powershell -NoProfile -Command "$me = [Diagnostics.Process]::GetCurrentProcess(); $me.PriorityClass = 'Idle'; $half = [Math]::Max(1, [int]([Environment]::ProcessorCount / 2)); $me.ProcessorAffinity = [IntPtr][long]([Math]::Pow(2, $half) - 1); $run = @(); foreach ($n in (Get-Content obj\autotest)) { $n = $n.Trim(); if (-not $n) { continue }; $draws = $n -notmatch '^(bot|ace|old|cuts|audio|career|roads)'; while (@($run | Where-Object { -not $_.HasExited }).Count -ge $half -or ($draws -and @($run | Where-Object { -not $_.HasExited -and $_.Draws }).Count -ge 4)) { Start-Sleep -Milliseconds 200 }; $p = Start-Process -FilePath .\awalk.exe -ArgumentList ('--test=' + $n) -PassThru; $null = $p.Handle; $p | Add-Member -NotePropertyName Draws -NotePropertyValue $draws; $run += $p }; foreach ($p in $run) { if (-not $p.WaitForExit(1200000)) { $p.Kill(); Write-Host 'SELF TEST: a part hung and was stopped' } elseif ($p.ExitCode -ne 0) { Write-Host ('SELF TEST: exit code ' + $p.ExitCode) } }"
  type test_results\log_*.txt
)
echo BUILD OK
exit /b 0
