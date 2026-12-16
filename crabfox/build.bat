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
rem goochie's soundfont collection: unpacked once into obj\sf (not committed), with a file listing for reference
if not exist obj mkdir obj
if not exist obj\sf if exist uploads\donkey_kong_country_soundfont_collection.zip powershell -NoProfile -Command "Expand-Archive -LiteralPath 'uploads\donkey_kong_country_soundfont_collection.zip' -DestinationPath 'obj\sf' -Force; Get-ChildItem -Recurse 'obj\sf' | ForEach-Object { '{0}`t{1}' -f $_.FullName.Substring((Resolve-Path 'obj\sf').Path.Length), $_.Length } | Out-File -Encoding utf8 'obj\sf_list.txt'"
rem goochie's fonts: bakso (comms text) and bigdex (everything else), unpacked into obj\fonts
if not exist obj\fonts powershell -NoProfile -Command "foreach($z in 'bakso_sapi','bigdex'){ if(Test-Path \"uploads\$z.zip\"){ Expand-Archive -LiteralPath \"uploads\$z.zip\" -DestinationPath \"obj\fonts\$z\" -Force } }; Get-ChildItem -Recurse 'obj\fonts' | ForEach-Object { $_.FullName + ' ' + $_.Length } | Out-File -Encoding utf8 'obj\fonts_list.txt'"
if not exist assets\bigdex.ttf if exist obj\fonts\bigdex\Bigdex.ttf copy /y obj\fonts\bigdex\Bigdex.ttf assets\bigdex.ttf >nul
if not exist assets\baksosapi.otf if exist obj\fonts\bakso_sapi\BaksoSapi.otf copy /y obj\fonts\bakso_sapi\BaksoSapi.otf assets\baksosapi.otf >nul
if exist assets\bigdex.ttf if not exist src\font_bigdex.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\bigdex.ttf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_bigdex.inc', $s.ToString())"
if exist assets\baksosapi.otf if not exist src\font_bakso.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\baksosapi.otf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_bakso.inc', $s.ToString())"
for %%m in (bigdex bakso) do if not exist src\font_%%m.inc echo 0, > src\font_%%m.inc
rem The underwater theme plays on the "Donkey Kong Country Exp (Sam Miller)" soundfont, baked into the exe as src\sf_deep.inc
if not exist assets\dkc_exp.sf2 if exist "obj\sf\Donkey Kong Country Exp (Sam Miller).sf2" copy /y "obj\sf\Donkey Kong Country Exp (Sam Miller).sf2" assets\dkc_exp.sf2 >nul
if exist assets\dkc_exp.sf2 if not exist src\sf_deep.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\dkc_exp.sf2'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\sf_deep.inc', $s.ToString())"
if not exist src\sf_deep.inc echo 0, > src\sf_deep.inc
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
rem Developer smoke test: only runs when obj\autotest exists (obj\ is never committed). Plays itself and saves pictures into test_results\.
if exist obj\autotest (
  if not exist test_results mkdir test_results
  start /wait "" crabfox.exe --shots
  type test_results\log.txt
)
echo BUILD OK
exit /b 0
