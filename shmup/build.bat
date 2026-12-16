@echo off
rem Builds shmup.exe (DEVIL'S GULCH) with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem Khronos' Vulkan headers are vendored in vkheaders\ (first build copies them from ..\murk when missing)
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist obj mkdir obj
if not exist assets mkdir assets
rem The music: two tracks made in REAPER from the instrument library on usbTypeF's I: drive (sessions and renders in
rem "I:\AI LAB\Studio\bridge"). tools\bake_music.ps1 cuts a seamless loop out of the second pass of each render and packs
rem it as ADPCM into assets\music_*.cfm (committed). src\music_*.inc is the byte list the exe includes, made from the .cfm.
rem Delete a .cfm to re-bake it from a new render.
set "MR=I:\AI LAB\Studio\bridge\renders"
if not exist assets\music_dust.cfm if exist "%MR%\shmup_dust_2362039_1.wav" powershell -NoProfile -ExecutionPolicy Bypass -File tools\bake_music.ps1 -In "%MR%\shmup_dust_2362039_1.wav" -Out assets\music_dust.cfm -Inc src\music_dust.inc -Start 51.2 -Len 51.2
if not exist assets\music_noon.cfm if exist "%MR%\shmup_noon_2000792.wav" powershell -NoProfile -ExecutionPolicy Bypass -File tools\bake_music.ps1 -In "%MR%\shmup_noon_2000792.wav" -Out assets\music_noon.cfm -Inc src\music_noon.inc -Start 44.6511628 -Len 44.6511628
for %%m in (dust noon) do if exist assets\music_%%m.cfm if not exist src\music_%%m.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\music_%%m.cfm'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 64 -eq 63){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\music_%%m.inc', $s.ToString())"
for %%m in (dust noon) do if not exist src\music_%%m.inc echo 0, > src\music_%%m.inc
for %%A in (assets\*.cfm) do echo music %%~nxA %%~zA bytes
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
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Feshmup.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o shmup.exe src/main.cpp -lwinmm -lgdi32 -luser32
goto done
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
copy /y shmup.exe shmup_prebuilt.exe >nul || (echo BUILD FAILED: could not copy shmup_prebuilt.exe & exit /b 1)
for %%A in (shmup_prebuilt.exe) do echo exe size %%~zA bytes
rem Developer smoke test: only runs when obj\autotest exists (obj\ is never committed). Plays itself and saves pictures into test_results\.
if exist obj\autotest (
  if not exist test_results mkdir test_results
  start /wait "" shmup.exe --shots
  type test_results\log.txt
)
echo BUILD OK
exit /b 0
