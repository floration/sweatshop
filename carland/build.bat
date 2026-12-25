@echo off
rem Builds carland.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem Khronos' Vulkan headers are vendored in vkheaders\ (the first build copies them from a sibling game when missing)
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\hangtown\vkheaders xcopy /e /i /q /y ..\hangtown\vkheaders vkheaders >nul
rem The HUD font (Park Lane) is baked into the exe: fonts\parklane.ttf becomes a byte list in src\font_parklane.inc
if not exist fonts mkdir fonts
if not exist fonts\parklane.ttf if exist uploads\parklane.regular.ttf copy /y uploads\parklane.regular.ttf fonts\parklane.ttf >nul
if not exist src\font_parklane.inc if exist fonts\parklane.ttf powershell -NoProfile -Command "[IO.File]::WriteAllText('src\font_parklane.inc', ([IO.File]::ReadAllBytes('fonts\parklane.ttf') -join ','))"
if not exist src\font_parklane.inc (echo BUILD FAILED: src\font_parklane.inc is missing & exit /b 1)
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -Ishaders -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
rem the same shader again for the cars, with see-through glass
"%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -Ishaders -DCAR_GLASS -o "src\spv\cars.frag.inc" "shaders\world.frag" || goto shaderfail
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
call :unlock carland.exe
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Fecarland.exe src\main.cpp /link /SUBSYSTEM:WINDOWS /MAP:obj\carland.map user32.lib gdi32.lib winmm.lib advapi32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
if not exist obj mkdir obj
call :unlock carland.exe
g++ -std=c++17 -O2 -static -mwindows -pthread -Ivkheaders -o carland.exe src/main.cpp -lwinmm -lgdi32 -luser32 -ladvapi32 -lws2_32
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
call :unlock carland_prebuilt.exe
copy /y carland.exe carland_prebuilt.exe >nul || (echo BUILD FAILED: could not copy carland_prebuilt.exe & exit /b 1)
rem Developer self-test: only runs when obj\autotest exists (obj\ is never committed).
rem Name parts in obj\autotest (say: details) to run only those, or write all for the lot. It drag-tests cars, generates
rem races, drives through each kind of land, runs traffic and a whole race on autopilot, and renders screenshots into test_results\.
if exist obj\autotest (
  if not exist test_results mkdir test_results
  rem The parts don't depend on each other, so they run side by side (five at a time, at low priority), each with its own log.
  if exist test_results\log*.txt del /q test_results\log*.txt
  powershell -NoProfile -Command "$all = 'roads','race','motorway','fleet','police','checkpoints','town','map','lands','worlds','stunts','garage','cars','details','life','ghosts'; $want = (Get-Content obj\autotest -Raw) -split '\W+'; $parts = @($all | Where-Object { $want -contains $_ }); if (-not $parts.Count) { $parts = $all }; Write-Host ('SELF TEST: ' + ($parts -join ', ')); $run = @(); foreach ($n in $parts) { while (@($run | Where-Object { -not $_.HasExited }).Count -ge 5) { Start-Sleep -Milliseconds 200 }; $p = Start-Process -FilePath .\carland.exe -ArgumentList ('--shots=' + $n) -PassThru; try { $p.PriorityClass = 'BelowNormal' } catch {}; $run += $p }; foreach ($p in $run) { if (-not $p.WaitForExit(420000)) { $p.Kill(); Write-Host 'SELF TEST: a part hung and was stopped' } }"
  type test_results\log_*.txt
)
echo BUILD OK
exit /b 0
