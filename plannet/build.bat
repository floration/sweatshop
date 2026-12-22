@echo off
rem Builds plannet.exe with whatever C++ compiler this PC has: Visual Studio or its Build Tools first, then g++.
rem If the Vulkan SDK's glslc is installed the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem Khronos' Vulkan headers are vendored in vkheaders\ (the first build copies them from a sibling game when missing)
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders is missing & exit /b 1)
if not exist obj mkdir obj
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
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
call :unlock plannet.exe
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Feplannet.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
call :unlock plannet.exe
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o plannet.exe src/main.cpp -lwinmm -lgdi32 -luser32
goto done
:unlock
rem A running game keeps its exe locked, but Windows still lets it be renamed: move it into obj\ so the build can write a new one.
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
call :unlock plannet_prebuilt.exe
copy /y plannet.exe plannet_prebuilt.exe >nul || (echo BUILD FAILED: could not copy plannet_prebuilt.exe & exit /b 1)
rem Developer self test: only when obj\autotest exists (obj\ is never committed). Each line is a part to run (see src\tests.h).
rem The parts run side by side, offscreen (no window, input or sound), and write to test_results\.
if exist obj\autotest (
  if not exist test_results mkdir test_results
  if exist test_results\log_*.txt del /q test_results\log_*.txt
  powershell -NoProfile -Command "$t = Get-Date; $run = @(); foreach ($n in (Get-Content obj\autotest)) { if (-not $n.Trim()) { continue }; $p = Start-Process -FilePath .\plannet.exe -ArgumentList ('--test=' + $n.Trim()) -PassThru; $null = $p.Handle; try { $p.PriorityClass = 'BelowNormal' } catch {}; $run += $p }; foreach ($p in $run) { if (-not $p.WaitForExit(90000)) { $p.Kill(); Write-Host 'SELF TEST: a part hung and was stopped' } elseif ($p.ExitCode -ne 0) { Write-Host ('SELF TEST: exit code ' + $p.ExitCode) } else { Write-Host ('  a part took {0:n0} s' -f ($p.ExitTime - $p.StartTime).TotalSeconds) } }; Write-Host ('Self tests took {0:n0} s' -f ((Get-Date) - $t).TotalSeconds)"
  type test_results\log_*.txt 2>nul
  if exist obj\fatal.txt type obj\fatal.txt
)
echo BUILD OK
exit /b 0
