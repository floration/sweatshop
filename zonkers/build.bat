@echo off
rem Builds zonkers.exe with whatever C++ compiler this PC has: Visual Studio or its Build Tools first, then g++.
rem If the Vulkan SDK's glslc is installed the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj
rem A new round of tests replaces the pictures of the last one: they add up, and disks fill.
if exist test.req del /q shots\*.png 2>nul
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\hangtown\vkheaders xcopy /e /i /q /y ..\hangtown\vkheaders vkheaders >nul
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -Ishaders -o src\spv\%%~nxf.inc %%f || goto shaderfail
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
call :unlock zonkers.exe
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Fezonkers.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib advapi32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
call :unlock zonkers.exe
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o zonkers.exe src/main.cpp -lwinmm -lgdi32 -luser32 -ladvapi32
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
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
call :unlock zonkers_prebuilt.exe
copy /y zonkers.exe zonkers_prebuilt.exe >nul || (echo BUILD FAILED: could not copy zonkers_prebuilt.exe & exit /b 1)
rem Developer checks: only when test.req exists (never committed). Each line is one part, for example "bots" or "shots models".
rem Everything runs without a window, sound or input, at idle priority on at most half the threads, because people use this PC.
if exist test.req (
  if not exist shots mkdir shots
  powershell -NoProfile -Command "$me = [Diagnostics.Process]::GetCurrentProcess(); $me.PriorityClass = 'Idle'; $half = [Math]::Max(1, [int]([Environment]::ProcessorCount / 2)); $me.ProcessorAffinity = [IntPtr][long]([Math]::Pow(2, $half) - 1); $run = @(); foreach ($n in (Get-Content test.req)) { $n = $n.Trim(); if ($n) { while (@($run | Where-Object { -not $_.HasExited }).Count -ge 4) { Start-Sleep -Milliseconds 200 }; $p = Start-Process -FilePath .\zonkers.exe -ArgumentList ('--' + $n) -PassThru; $null = $p.Handle; $run += $p } }; foreach ($p in $run) { if (-not $p.WaitForExit(540000)) { $p.Kill(); 'TEST HUNG' } elseif ($p.ExitCode -ne 0) { 'TEST exit code ' + $p.ExitCode } }"
  type obj\test_*.log 2>nul
  del /q obj\test_*.log test.req 2>nul
)
echo BUILD OK
exit /b 0
