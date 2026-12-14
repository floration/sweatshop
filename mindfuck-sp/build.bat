@echo off
rem Builds mindfuck-sp.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem Khronos' Vulkan headers are vendored in vkheaders\ (first build copies them from ..\murk when missing)
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
rem The HUD font (Determination) is baked into the exe as the byte list src\font_determination.inc
if not exist assets mkdir assets
if exist assets\BMcorrode.ttf del /q assets\BMcorrode.ttf
if exist src\font_bmcorrode.inc del /q src\font_bmcorrode.inc
if not exist assets\determination.ttf if exist uploads\determination.ttf copy /y uploads\determination.ttf assets\determination.ttf >nul
if exist assets\determination.ttf if not exist src\font_determination.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\determination.ttf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_determination.inc', $s.ToString())"
if not exist src\font_determination.inc echo 0, > src\font_determination.inc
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
if not exist obj mkdir obj
call :assets
set "NEEDBAKE="
if not exist src\sprites.inc set "NEEDBAKE=1"
if not exist src\killers.inc set "NEEDBAKE=1"
if exist obj\rebake set "NEEDBAKE=1"
if defined NEEDBAKE (
  echo Baking the pistol sprites and the killers
  if not exist test_results mkdir test_results
  cl /nologo /std:c++17 /O2 /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /Foobj\ /Feobj\bake.exe tools\bake.cpp >obj\bake_build.txt || (type obj\bake_build.txt & echo BUILD FAILED: sprite baker did not compile & exit /b 1)
  obj\bake.exe || (echo BUILD FAILED: sprite bake failed & exit /b 1)
)
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Femindfuck-sp.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib advapi32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o mindfuck-sp.exe src/main.cpp -lwinmm -lgdi32 -luser32 -ladvapi32
goto done
:assets
rem the hand rig, its skin and the pistol: source files for tools\bake.cpp (only needed to re-bake src\sprites.inc)
if not exist assets\hands mkdir assets\hands
if not exist assets\hands\arms.fbx if exist uploads\MyRiggedArms2.fbx copy /y uploads\MyRiggedArms2.fbx assets\hands\arms.fbx >nul
if not exist assets\hands\arms_diffuse.png if exist uploads\young_lightskinned_male_diffuse.png copy /y uploads\young_lightskinned_male_diffuse.png assets\hands\arms_diffuse.png >nul
if not exist assets\hands\g17.glb if exist uploads\free_-_g17_9mm.glb copy /y uploads\free_-_g17_9mm.glb assets\hands\g17.glb >nul
rem the PSX killers (src\killers.inc is baked from these; a Character_Killer_XX.png dropped in assets\killers becomes its texture)
if not exist assets\killers mkdir assets\killers
for %%f in (uploads\Character_Killer*.fbx uploads\Character_Killer*.png) do if not exist assets\killers\%%~nxf copy /y %%f assets\killers\ >nul
exit /b 0
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
copy /y mindfuck-sp.exe mindfuck-sp_prebuilt.exe >nul || (echo BUILD FAILED: could not copy mindfuck-sp_prebuilt.exe & exit /b 1)
rem Developer smoke test: only runs when obj\autotest exists (obj\ is never committed). Renders a few shots into test_results\.
if exist obj\autotest (
  if not exist test_results mkdir test_results
  .\mindfuck-sp.exe --shots
  type test_results\log.txt
)
echo BUILD OK
exit /b 0
