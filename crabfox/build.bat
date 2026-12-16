@echo off
rem Builds crabfox.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem Khronos' Vulkan headers are vendored in vkheaders\ (first build copies them from ..\murk when missing)
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
rem The text font (Determination) is baked into the exe as the byte list src\font_determination.inc
if not exist assets mkdir assets
if not exist assets\determination.ttf if exist ..\mindfuck-sp\assets\determination.ttf copy /y ..\mindfuck-sp\assets\determination.ttf assets\determination.ttf >nul
if exist assets\determination.ttf if not exist src\font_determination.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\determination.ttf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_determination.inc', $s.ToString())"
if not exist src\font_determination.inc echo 0, > src\font_determination.inc
rem The matcaps (crab, bullets) are baked into the exe as raw 256x256 RGB byte lists src\matcap_*.inc
if not exist assets\matcap_crab.png if exist uploads\9D282A_38191D_DFC6CD_D6495A-256px.png copy /y uploads\9D282A_38191D_DFC6CD_D6495A-256px.png assets\matcap_crab.png >nul
if not exist assets\matcap_bullet.png if exist uploads\F75F0B_461604_9A3004_FB9D2F-256px.png copy /y uploads\F75F0B_461604_9A3004_FB9D2F-256px.png assets\matcap_bullet.png >nul
if not exist assets\matcap_gold.png if exist uploads\E6BF3C_5A4719_977726_FCFC82-256px.png copy /y uploads\E6BF3C_5A4719_977726_FCFC82-256px.png assets\matcap_gold.png >nul
if not exist assets\matcap_red.png if exist uploads\image.png copy /y uploads\image.png assets\matcap_red.png >nul
for %%m in (crab bullet gold red) do if exist assets\matcap_%%m.png if not exist src\matcap_%%m.inc powershell -NoProfile -Command "Add-Type -AssemblyName System.Drawing; $i=[Drawing.Bitmap]::FromFile((Resolve-Path 'assets\matcap_%%m.png').Path); $b=New-Object Drawing.Bitmap 256,256; $g=[Drawing.Graphics]::FromImage($b); $g.InterpolationMode='HighQualityBicubic'; $g.DrawImage($i,0,0,256,256); $s=New-Object Text.StringBuilder; for($y=0;$y -lt 256;$y++){ for($x=0;$x -lt 256;$x++){ $c=$b.GetPixel($x,$y); [void]$s.Append($c.R).Append(',').Append($c.G).Append(',').Append($c.B).Append(',') }; [void]$s.Append([char]10) }; [IO.File]::WriteAllText('src\matcap_%%m.inc', $s.ToString())"
rem The bullet orb: goochie's green ball matcap, hue-swapped to saturated orange while baking (keeps its shading and highlight)
if not exist assets\matcap_orb.png if exist uploads\80CA23_B7EE37_D5FA4C_A3E434-256px.png copy /y uploads\80CA23_B7EE37_D5FA4C_A3E434-256px.png assets\matcap_orb.png >nul
if exist assets\matcap_orb.png if not exist src\matcap_orb.inc powershell -NoProfile -Command "Add-Type -AssemblyName System.Drawing; $i=[Drawing.Bitmap]::FromFile((Resolve-Path 'assets\matcap_orb.png').Path); $b=New-Object Drawing.Bitmap 256,256; $g=[Drawing.Graphics]::FromImage($b); $g.InterpolationMode='HighQualityBicubic'; $g.DrawImage($i,0,0,256,256); $s=New-Object Text.StringBuilder; for($y=0;$y -lt 256;$y++){ for($x=0;$x -lt 256;$x++){ $c=$b.GetPixel($x,$y); $mx=[Math]::Max($c.R,[Math]::Max($c.G,$c.B)); $mn=[Math]::Min($c.R,[Math]::Min($c.G,$c.B)); $v=$mx; $sa=0; if($mx -gt 0){$sa=($mx-$mn)/$mx}; $sa=[Math]::Min(1.0,$sa*1.25+0.08); $r=[int]$v; $gg=[int]($v*(1-$sa*0.62)); $bb=[int]($v*(1-$sa)); [void]$s.Append($r).Append(',').Append($gg).Append(',').Append($bb).Append(',') }; [void]$s.Append([char]10) }; [IO.File]::WriteAllText('src\matcap_orb.inc', $s.ToString())"
for %%m in (crab bullet orb gold red) do if not exist src\matcap_%%m.inc echo 0, > src\matcap_%%m.inc
if not exist obj mkdir obj
rem goochie's fonts: bakso (comms text) and bigdex (everything else), unpacked into obj\fonts
if not exist obj\fonts powershell -NoProfile -Command "foreach($z in 'bakso_sapi','bigdex'){ if(Test-Path \"uploads\$z.zip\"){ Expand-Archive -LiteralPath \"uploads\$z.zip\" -DestinationPath \"obj\fonts\$z\" -Force } }; Get-ChildItem -Recurse 'obj\fonts' | ForEach-Object { $_.FullName + ' ' + $_.Length } | Out-File -Encoding utf8 'obj\fonts_list.txt'"
if not exist assets\bigdex.ttf if exist obj\fonts\bigdex\Bigdex.ttf copy /y obj\fonts\bigdex\Bigdex.ttf assets\bigdex.ttf >nul
if not exist assets\baksosapi.otf if exist obj\fonts\bakso_sapi\BaksoSapi.otf copy /y obj\fonts\bakso_sapi\BaksoSapi.otf assets\baksosapi.otf >nul
if exist assets\bigdex.ttf if not exist src\font_bigdex.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\bigdex.ttf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_bigdex.inc', $s.ToString())"
if exist assets\baksosapi.otf if not exist src\font_bakso.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\baksosapi.otf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_bakso.inc', $s.ToString())"
rem goochie's Pear Soda: the UI font now (HUD, menus), drawn at its own pixel size
if not exist obj\fonts\pearsoda if exist uploads\pearsoda.zip powershell -NoProfile -Command "Expand-Archive -LiteralPath 'uploads\pearsoda.zip' -DestinationPath 'obj\fonts\pearsoda' -Force; Get-ChildItem -Recurse 'obj\fonts\pearsoda' | ForEach-Object { $_.FullName + ' ' + $_.Length } | Out-File -Encoding utf8 'obj\pearsoda_list.txt'"
if not exist assets\pearsoda.ttf if exist obj\fonts\pearsoda powershell -NoProfile -Command "$f = Get-ChildItem -Recurse 'obj\fonts\pearsoda' -Include *.ttf | Select-Object -First 1; if (-not $f) { $f = Get-ChildItem -Recurse 'obj\fonts\pearsoda' -Include *.otf | Select-Object -First 1 }; if ($f) { Copy-Item $f.FullName 'assets\pearsoda.ttf' }"
if exist assets\pearsoda.ttf if not exist src\font_pearsoda.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\pearsoda.ttf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_pearsoda.inc', $s.ToString())"
for %%m in (bigdex bakso pearsoda) do if not exist src\font_%%m.inc echo 0, > src\font_%%m.inc
rem The music: two tracks made in REAPER from the instrument library on usbTypeF's I: drive (projects and renders live in
rem "I:\AI LAB\Studio\bridge"). tools\bake_music.ps1 cuts a seamless loop out of each render and packs it as ADPCM into
rem assets\music_*.cfm (committed) and src\music_*.inc (what the exe includes). Delete the .cfm to re-bake from a new render.
set "MR=I:\AI LAB\Studio\bridge\renders"
if not exist assets\music_deep.cfm if exist "%MR%\crabfox_deep_9881594.wav" powershell -NoProfile -ExecutionPolicy Bypass -File tools\bake_music.ps1 -In "%MR%\crabfox_deep_9881594.wav" -Out assets\music_deep.cfm -Inc src\music_deep.inc -Start 106.6666667 -Len 106.6666667
if not exist assets\music_sunset.cfm if exist "%MR%\crabfox_sunset_9915715.wav" powershell -NoProfile -ExecutionPolicy Bypass -File tools\bake_music.ps1 -In "%MR%\crabfox_sunset_9915715.wav" -Out assets\music_sunset.cfm -Inc src\music_sunset.inc -Start 54.8571429 -Len 54.8571429
for %%m in (deep sunset) do if exist assets\music_%%m.cfm if not exist src\music_%%m.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\music_%%m.cfm'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 64 -eq 63){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\music_%%m.inc', $s.ToString())"
for %%m in (deep sunset) do if not exist src\music_%%m.inc echo 0, > src\music_%%m.inc
rem usbTypeF's request: "Tidepool Breaks", a 5:39 underwater jungle loop (not in the exe yet), kept as music\tidepool_breaks_loop.ogg
if not exist music mkdir music
if not exist music\tidepool_breaks_loop.ogg if exist "%MR%\tidepool_breaks_loop_436097.ogg" copy /y "%MR%\tidepool_breaks_loop_436097.ogg" music\tidepool_breaks_loop.ogg >nul
for %%A in (music\*.ogg) do echo music %%~nxA %%~zA bytes
rem the old soundfont-sampler version of the underwater theme is gone; clear out its leftovers
if exist src\sf_deep.inc del src\sf_deep.inc
if exist src\sf2.h del src\sf2.h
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
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Fecrabfox.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o crabfox.exe src/main.cpp -lwinmm -lgdi32 -luser32
goto done
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
copy /y crabfox.exe crabfox_prebuilt.exe >nul || (echo BUILD FAILED: could not copy crabfox_prebuilt.exe & exit /b 1)
for %%A in (crabfox_prebuilt.exe) do echo exe size %%~zA bytes
rem Developer smoke test: only runs when obj\autotest exists (obj\ is never committed). Plays itself and saves pictures into test_results\.
if exist obj\autotest (
  if not exist test_results mkdir test_results
  start /wait "" crabfox.exe --shots
  type test_results\log.txt
)
echo BUILD OK
exit /b 0
