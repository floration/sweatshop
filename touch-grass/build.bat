@echo off
rem Builds touchgrass.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem The vendored Vulkan headers come from a sibling project the first time (they are committed afterwards).
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
rem The settings / debug UI font (Minecraftia, goochie's pick) is baked into the exe: assets\minecraftia.ttf becomes
rem src\font_minecraftia.inc
if not exist assets mkdir assets
if not exist assets\minecraftia.ttf if exist uploads\Minecraftia-Regular.ttf copy /y uploads\Minecraftia-Regular.ttf assets\minecraftia.ttf >nul
if not exist src\font_minecraftia.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\minecraftia.ttf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_minecraftia.inc', $s.ToString())"
if not exist src\font_minecraftia.inc (echo BUILD FAILED: font missing & exit /b 1)
rem Grass blade maps (albedo, normal, roughness) from the scan in uploads\, only when the scan or the script changed.
powershell -NoProfile -ExecutionPolicy Bypass -File tools_bake_grass.ps1 || (echo BUILD FAILED: grass texture bake & exit /b 1)
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.0 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
rem the grass blades' sun shadow map pass: grass.frag cut down to its alpha test
"%GLSLC%" --target-env=vulkan1.0 -O -mfmt=c -DSHADOW_PASS -o "src\spv\grass_shadow.frag.inc" shaders\grass.frag || goto shaderfail
:compiler
rem A running game locks its exe; Windows still lets a running exe be renamed, so move locked ones aside.
del /q touchgrass_old*.exe >nul 2>nul
if exist touchgrass.exe del /q touchgrass.exe >nul 2>nul
if exist touchgrass.exe ren touchgrass.exe touchgrass_old%RANDOM%.exe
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
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Fetouchgrass.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o touchgrass.exe src/main.cpp -lwinmm -lgdi32 -luser32
goto done
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
if exist touchgrass_prebuilt.exe del /q touchgrass_prebuilt.exe >nul 2>nul
if exist touchgrass_prebuilt.exe ren touchgrass_prebuilt.exe touchgrass_oldpre%RANDOM%.exe
copy /y touchgrass.exe touchgrass_prebuilt.exe >nul || (echo BUILD FAILED: could not copy touchgrass_prebuilt.exe & exit /b 1)
rem Font check: the exe draws its UI font into obj\font_preview.png and exits (no window).
if not exist obj mkdir obj
start /wait "" touchgrass.exe --fontdump
if exist obj\font_info.txt type obj\font_info.txt
rem Render tests (developer only): if obj\shots.txt has lines, the exe renders each into obj\shots\<name>.png in a
rem window that is never shown, and writes obj\shots\log.txt (fps, GPU ms per pass, warnings). See main.cpp runShots.
if exist obj\shots.txt for %%A in (obj\shots.txt) do if %%~zA GTR 2 (
  echo Running render tests
  start /wait "" touchgrass.exe --shots
  if exist obj\shots\log.txt type obj\shots\log.txt
)
echo BUILD OK
exit /b 0
