@echo off
rem Builds multiplayer64.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem The engine started life as ..\murk. Anything missing here (a fresh checkout without it) is taken from there once.
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders\vulkan\vulkan_core.h xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
if not exist src mkdir src
if not exist shaders mkdir shaders
for %%f in (base.h net.h audio.h ui.h meshes.h world.h render.h scene.h game.h shaders_spv.h font_bmcorrode.inc) do if not exist src\%%f if exist ..\murk\src\%%f copy /y ..\murk\src\%%f src\%%f >nul
for %%f in (common.glsl fx.vert fx.frag grass.vert grass.frag mesh.vert mesh.frag post.vert post.frag sky.vert sky.frag terrain.vert terrain.frag ui.vert ui.frag) do if not exist shaders\%%f if exist ..\murk\shaders\%%f copy /y ..\murk\shaders\%%f shaders\%%f >nul
rem The HUD font: an LCD face, normal (L) and bold (N), kept in fonts\ and baked into src\font_lcd_*.inc as bytes for the exe
if not exist fonts mkdir fonts
if not exist fonts\lcd_normal.ttf if exist uploads\LCDM2L__.TTF copy /y uploads\LCDM2L__.TTF fonts\lcd_normal.ttf >nul
if not exist fonts\lcd_bold.ttf if exist uploads\LCDM2N__.TTF copy /y uploads\LCDM2N__.TTF fonts\lcd_bold.ttf >nul
if exist src\font_hud.inc del /q src\font_hud.inc
if exist fonts\DoubleHomicide.ttf del /q fonts\DoubleHomicide.ttf
if exist src\font_mania.inc del /q src\font_mania.inc
if exist fonts\mania.ttf del /q fonts\mania.ttf
for %%n in (normal bold) do if exist fonts\lcd_%%n.ttf if not exist src\font_lcd_%%n.inc powershell -NoProfile -ExecutionPolicy Bypass -Command "$b=[IO.File]::ReadAllBytes((Resolve-Path 'fonts\lcd_%%n.ttf')); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]); [void]$s.Append(','); if($i %% 40 -eq 39){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText((Join-Path (Get-Location) 'src\font_lcd_%%n.inc'), $s.ToString())"
if not exist src\font_lcd_normal.inc (echo BUILD FAILED: src\font_lcd_normal.inc missing - put lcd_normal.ttf in fonts\ & exit /b 1)
if not exist src\font_lcd_bold.inc (echo BUILD FAILED: src\font_lcd_bold.inc missing - put lcd_bold.ttf in fonts\ & exit /b 1)
rem The pistol is mindfuck-sp's 2D Glock 17 (sprites baked offline from the G17 model); taken from there once and kept here
if not exist src\glock_sprites.inc if exist ..\mindfuck-sp\src\sprites.inc copy /y ..\mindfuck-sp\src\sprites.inc src\glock_sprites.inc >nul
if not exist src\glock_sprites.inc (echo BUILD FAILED: src\glock_sprites.inc missing & exit /b 1)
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
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Feobj\multiplayer64.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib ws2_32.lib advapi32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
if not exist obj mkdir obj
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o obj/multiplayer64.exe src/main.cpp -lws2_32 -lwinmm -lgdi32 -luser32 -ladvapi32
goto done
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
rem linked in obj\ first, so a copy of the game left running doesn't block the build
copy /y obj\multiplayer64.exe multiplayer64.exe >nul 2>nul || echo note: multiplayer64.exe is in use (the game is running), only the prebuilt was updated
copy /y obj\multiplayer64.exe multiplayer64_prebuilt.exe >nul || (echo BUILD FAILED: could not copy multiplayer64_prebuilt.exe & exit /b 1)
rem Self-test, only when obj\autotest exists: panoptik played by bots with no window (obj\simcage.log), then a hidden, muted run that saves pictures (obj\cage_*.png)
if not exist obj\autotest goto ok
echo Self-test
del /q obj\cage_*.bmp obj\cage_*.png 2>nul
start "" /wait /b /low obj\multiplayer64.exe --simcage --mute --log simcage.log
start "" /wait /b /low obj\multiplayer64.exe --hidden --windowed --mute --auto --solo --mode panoptik --seconds 45 --shotevery 240 --shot cage --log cage.log
powershell -NoProfile -ExecutionPolicy Bypass -Command "Add-Type -AssemblyName System.Drawing; Get-ChildItem 'obj\cage_*.bmp' | ForEach-Object { $b=[Drawing.Image]::FromFile($_.FullName); $b.Save(($_.FullName -replace 'bmp$','png'),[Drawing.Imaging.ImageFormat]::Png); $b.Dispose(); Remove-Item $_.FullName }"
findstr "SIM" obj\simcage.log
findstr /c:"validation" /c:"round" /c:"clean" obj\cage.log
:ok
echo BUILD OK
exit /b 0
