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
if exist src\glock_sprites.inc del /q src\glock_sprites.inc
rem The clay: only resculpted (Blender, headless) when asked, otherwise the committed src\clay_*.inc are used.
rem obj\clay.req: the soldier and the weapons. obj\guns.req: only the weapons and the hands that hold them
if not exist obj\clay.req if not exist obj\guns.req goto clayok
set "BL="
for /d %%d in ("%ProgramFiles%\Blender Foundation\Blender *") do if exist "%%d\blender.exe" set "BL=%%d\blender.exe"
if not defined BL (echo BUILD FAILED: obj\*.req asks for new clay but Blender isn't installed & exit /b 1)
if exist obj\clay.req call :sculpt clay_soldier || exit /b 1
call :sculpt clay_weapons || exit /b 1
del /q obj\clay.req obj\guns.req 2>nul
goto clayok
:sculpt
echo Sculpting: %1
"%BL%" -b --python-exit-code 1 -P tools\%1.py > obj\%1.log 2>&1 || (findstr /c:"Error" /c:"line " /c:"CLAY" obj\%1.log & echo BUILD FAILED: tools\%1.py, see obj\%1.log & exit /b 1)
findstr /c:"CLAY" obj\%1.log
exit /b 0
:clayok
if not exist src\clay_soldier.inc (echo BUILD FAILED: src\clay_soldier.inc missing & exit /b 1)
if not exist src\clay_weapons.inc (echo BUILD FAILED: src\clay_weapons.inc missing & exit /b 1)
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
rem Self-test, only when obj\autotest exists. It lists what to run, a word a line: simcage (hitbox played by bots, no window, obj\simcage.log),
rem pose (the soldier in every pose), or a game's name (20 s of it played by bots, hidden and muted). Pictures end up in obj\sheet_*.png, four to a sheet
if not exist obj\autotest goto ok
echo Self-test
del /q obj\t_*.bmp obj\sheet_*.png obj\cage_*.png 2>nul
for /f "usebackq" %%m in ("obj\autotest") do (
  if /i "%%m"=="fontdump" (start "" /wait /b /low obj\multiplayer64.exe --fontdump --mute --log fontdump.log
  ) else if /i "%%m"=="simcage" (start "" /wait /b /low obj\multiplayer64.exe --simcage --mute --log simcage.log & findstr "SIM" obj\simcage.log
  ) else if /i "%%m"=="simdark" (start "" /wait /b /low obj\multiplayer64.exe --simdark --mute --log simdark.log & findstr "SIM" obj\simdark.log
  ) else if /i "%%m"=="simmoon" (start "" /wait /b /low obj\multiplayer64.exe --simmoon --mute --log simmoon.log & findstr "SIM" obj\simmoon.log
  ) else if /i "%%m"=="simjungle" (start "" /wait /b /low obj\multiplayer64.exe --simjungle --mute --log simjungle.log & findstr "SIM" obj\simjungle.log
  ) else if /i "%%m"=="simring" (start "" /wait /b /low obj\multiplayer64.exe --simring --mute --log simring.log & findstr "SIM bullseye" obj\simring.log
  ) else if /i "%%m"=="ring" (start "" /wait /b /low obj\multiplayer64.exe --hidden --windowed --mute --validate --auto --solo --mode bullseye --ringshots --size 800x450 --seconds 40 --shot t_ring --log t_ring.log & findstr /c:"validation" /c:"bullseye" obj\t_ring.log
  ) else if /i "%%m"=="simfreight" (start "" /wait /b /low obj\multiplayer64.exe --simfreight --mute --log simfreight.log & findstr "SIM" obj\simfreight.log
  ) else if /i "%%m"=="void" (start "" /wait /b /low obj\multiplayer64.exe --hidden --windowed --mute --validate --auto --solo --mode canopy --jungleshots --size 800x450 --seconds 32 --shot t_void --log t_void.log & findstr /c:"validation" obj\t_void.log
  ) else if /i "%%m"=="sky" (start "" /wait /b /low obj\multiplayer64.exe --hidden --windowed --mute --validate --auto --solo --mode moons --skyshots --size 800x450 --seconds 9 --shot t_sky --log t_sky.log & findstr /c:"validation" /c:"sky " obj\t_sky.log
  ) else if /i "%%m"=="warn" (start "" /wait /b /low obj\multiplayer64.exe --hidden --windowed --mute --validate --auto --solo --mode moons --warnshots --size 800x450 --seconds 9 --shot t_warn --log t_warn.log & findstr /c:"validation" /c:"warn " obj\t_warn.log
  ) else if /i "%%m"=="hud" (start "" /wait /b /low obj\multiplayer64.exe --hidden --windowed --mute --validate --auto --solo --mode murk --hudshots --size 1600x900 --seconds 14 --shotevery 300 --shot t_hud --log t_hud.log & findstr /c:"validation" /c:"hud: " obj\t_hud.log
  ) else if /i "%%m"=="displays" (start "" /wait /b /low obj\multiplayer64.exe --hidden --windowed --mute --validate --menushots --size 1920x1080 --frames 501 --shotevery 100 --shot t_hud_menu --log t_dmenu.log
    start "" /wait /b /low obj\multiplayer64.exe --hidden --windowed --mute --validate --auto --ctf --ctfshots --size 1920x1080 --frames 1001 --shotevery 200 --shot t_hud_ctf --log t_dctf.log
    for %%g in (murk pop-a-lot blackout canopy) do start "" /wait /b /low obj\multiplayer64.exe --hidden --windowed --mute --validate --auto --solo --mode %%g --hudpics --size 1920x1080 --seconds 16 --shotevery 500 --shot t_hud_%%g --log t_d%%g.log
    start "" /wait /b /low obj\multiplayer64.exe --hidden --windowed --mute --validate --auto --solo --mode hitbox --hudpics --cageend --size 1920x1080 --seconds 26 --shot t_hud_end --log t_dend.log
    findstr /c:"validation errors" obj\t_d*.log
  ) else if /i "%%m"=="orbit" (start "" /wait /b /low obj\multiplayer64.exe --hidden --windowed --mute --validate --auto --solo --mode moons --orbitshots --size 800x450 --seconds 20 --shot t_orbit --log t_orbit.log & findstr /c:"validation" obj\t_orbit.log
  ) else if /i "%%m"=="hotgloves" (start "" /wait /b /low obj\multiplayer64.exe --hidden --windowed --mute --validate --auto --solo --mode punchbowl --hotshots --size 800x450 --seconds 40 --shot t_hotgloves --log t_hotgloves.log & findstr /c:"validation" obj\t_hotgloves.log
  ) else if /i "%%m"=="flashes" (start "" /wait /b /low obj\multiplayer64.exe --hidden --windowed --mute --validate --auto --solo --mode blackout --flashshots --size 800x450 --seconds 60 --shot t_flashes --log t_flashes.log & findstr /c:"validation" obj\t_flashes.log
  ) else if /i "%%m"=="perf" (for %%g in (hitbox murk pop-a-lot canopy) do start "" /wait /b obj\multiplayer64.exe --hidden --windowed --mute --novsync --perf --auto --solo --mode %%g --size 1920x1080 --seconds 50 --log t_perf_%%g.log & findstr /c:"swapchain" /c:"perf " obj\t_perf_%%g.log
  ) else if /i "%%m"=="pose" (start "" /wait /b /low obj\multiplayer64.exe --hidden --windowed --mute --validate --posetest --lines 450 --size 800x450 --shot t_pose --log t_pose.log & findstr /c:"validation" obj\t_pose.log
  ) else if /i "%%m"=="guns" (start "" /wait /b /low obj\multiplayer64.exe --hidden --windowed --mute --validate --posetest --guntest --lines 450 --size 800x450 --shot t_guns --log t_guns.log & findstr /c:"validation" obj\t_guns.log
  ) else if /i "%%m"=="cageend" (start "" /wait /b /low obj\multiplayer64.exe --hidden --windowed --mute --validate --auto --solo --mode hitbox --cageend --size 800x450 --seconds 26 --shot t_cageend --log t_cageend.log & findstr /c:"validation" /c:"cageend" obj\t_cageend.log
  ) else (start "" /wait /b /low obj\multiplayer64.exe --hidden --windowed --mute --validate --auto --solo --mode %%m --size 800x450 --seconds 20 --shotevery 150 --shot t_%%m --log t_%%m.log & findstr /c:"validation" obj\t_%%m.log)
)
powershell -NoProfile -ExecutionPolicy Bypass -Command "Add-Type -AssemblyName System.Drawing; Get-ChildItem 'obj\t_hud_*.bmp' | ForEach-Object { $b=[Drawing.Image]::FromFile($_.FullName); $b.Save((Join-Path (Get-Location) ('obj\sheet_'+$_.BaseName.Substring(2)+'_full.png')),[Drawing.Imaging.ImageFormat]::Png); $b.Dispose() }; Get-ChildItem 'obj\t_*.bmp' | Group-Object { $_.BaseName -replace '_\d+$','' } | ForEach-Object { $f=@($_.Group | Sort-Object { $_.Name.Length }, Name); for($i=0;$i -lt $f.Count;$i+=4){ $s=New-Object Drawing.Bitmap 1600,900; $g=[Drawing.Graphics]::FromImage($s); for($j=0;$j -lt 4 -and $i+$j -lt $f.Count;$j++){ $b=[Drawing.Image]::FromFile($f[$i+$j].FullName); $g.DrawImage($b,800*($j %% 2),450*[int][Math]::Floor($j/2),800,450); $b.Dispose() }; $g.Dispose(); $s.Save((Join-Path (Get-Location) ('obj\sheet_{0}_{1:d2}.png' -f $_.Name.Substring(2),($i/4))),[Drawing.Imaging.ImageFormat]::Png); $s.Dispose() } }; Remove-Item 'obj\t_*.bmp'"
:ok
echo BUILD OK
exit /b 0
