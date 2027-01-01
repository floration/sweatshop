@echo off
rem Builds and-nothing-remained.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
rem The sprites are only made again when asked (the finished ones are in assets\):
rem   obj\sprites.req  the enemies, out of ..\multiplayer64's soldier, with Blender. What it says goes to tools\sprites.py: test, render, pack
rem                    with "masked" in front it's the masked man instead (tools\masked.py), with "warden" the fat one (tools\warden.py), "enforcer" the huge one (tools\enforcer.py),
rem                    with "orange" or "white" the soldier in one of the two hazmat suits (tools\hazmat.py)
rem                    with "torso", "centipede" or "spider" one of the creatures in its three variants (tools\creatures.py), with "rat" or "bigrat" the rats (tools\rats.py), with "dog" the three dogs (tools\dogs.py), with "bones" the bones lying around (tools\bones.py)
rem                    with "burner" the one who floats and burns (tools\burner.py), with "diver" the one with the mine (tools\diver.py)
rem   obj\guns.req     the guns in first person: modeled by tools\weapons.py (Blender), baked flat by ..\gg3d22d. What it says: "all", or names of guns and then "pack";
rem                    "test" and names only bakes them to look at (obj\bk\gg\obj\test_bake\output)
rem                    "look" and names only draws the hands quickly from all sides into obj\look_<gun>.png, no bake
rem   obj\rifles.req   the enemies' sniper rifle (src\rifles.inc), with Blender
rem   obj\icons.req    the inventory's pictures (assets\icons.bin, src\icons.inc), with Blender and ..\chest-nut's tools
setlocal
cd /d "%~dp0"
set "N=and-nothing-remained"
if not exist obj mkdir obj
if not exist assets mkdir assets
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\multiplayer64\vkheaders\vulkan\vulkan_core.h xcopy /e /i /q /y ..\multiplayer64\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
where cl >nul 2>nul && goto tools
set "VSI=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
if not exist "%VSI%\vswhere.exe" goto tools
set "VS="
for /f "usebackq delims=" %%i in (`"%VSI%\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if defined VS call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
:tools
set "CLT=cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS"
set "BL="
for /d %%d in ("%ProgramFiles%\Blender Foundation\Blender *") do if exist "%%d\blender.exe" set "BL=%%d\blender.exe"
for %%s in (rifles icons) do if exist obj\%%s.req (
  if not defined BL (echo BUILD FAILED: obj\%%s.req asks for Blender, which isn't installed & exit /b 1)
  del /q obj\%%s.req
  "%BL%" -b --python-exit-code 1 -P tools\%%s.py > obj\%%s.log 2>&1 || (findstr /c:"Error" /c:"line " obj\%%s.log & echo BUILD FAILED: tools\%%s.py, see obj\%%s.log & exit /b 1)
  findstr /c:"CLAY " /c:"ICONS" /c:"FIT" obj\%%s.log
)
if not exist obj\sprites.req goto guns
%CLT% /I..\multiplayer64\vkheaders /Foobj\ /Feobj\posedump.exe tools\posedump.cpp /link winmm.lib ws2_32.lib user32.lib gdi32.lib advapi32.lib || (echo BUILD FAILED: posedump & exit /b 1)
obj\posedump.exe || (echo BUILD FAILED: posedump & exit /b 1)
if not defined BL (echo BUILD FAILED: obj\sprites.req asks for new sprites but Blender isn't installed & exit /b 1)
set "WHAT="
set /p WHAT=<obj\sprites.req
del /q obj\sprites.req
echo Sprites: %WHAT%
"%BL%" -b --python-exit-code 1 -P tools\sprites.py -- %WHAT% > obj\sprites.log 2>&1 || (findstr /c:"Error" /c:"line " obj\sprites.log & echo BUILD FAILED: tools\sprites.py, see obj\sprites.log & exit /b 1)
findstr /c:"BUILT" /c:"POSES"/c:"SECONDS" /c:"PACKED" obj\sprites.log
echo Sprites are done, run build.bat again to pack them and build the game
exit /b 0
:guns
if not exist obj\guns.req goto packs
set "WHAT="
set /p WHAT=<obj\guns.req
del /q obj\guns.req
set "GUNTEST="
for /f "tokens=1,*" %%a in ("%WHAT%") do (if "%%a"=="test" set "GUNTEST=1"& set "WHAT=%%b")
if "%WHAT%"=="all" set "WHAT=knife glock glocks mossberg colt sniper thermal mp mps"
if "%WHAT%"=="pack" goto gunpack
if not defined BL (echo BUILD FAILED: obj\guns.req asks for Blender, which isn't installed & exit /b 1)
echo Guns: %WHAT%
if not "%WHAT:look=%"=="%WHAT%" (
  start "" /wait /b /low "%BL%" -b --python-exit-code 1 -P tools\weapons.py -- %WHAT% > obj\weapons.log 2>&1 || (findstr /c:"Error" /c:"line " obj\weapons.log & echo BUILD FAILED: tools\weapons.py, see obj\weapons.log & exit /b 1)
  findstr /b /c:"LOOK" /c:"THUMB" /c:"WRIST" /c:"TRIGGER" obj\weapons.log
  exit /b 0
)
"%BL%" -b --python-exit-code 1 -P tools\weapons.py -- %WHAT% > obj\weapons.log 2>&1 || (findstr /c:"Error" /c:"line " obj\weapons.log & echo BUILD FAILED: tools\weapons.py, see obj\weapons.log & exit /b 1)
findstr /b /c:"GUN" obj\weapons.log
if not exist obj\bk\gg\test_results mkdir obj\bk\gg\test_results
if not exist obj\bk\gg\obj mkdir obj\bk\gg\obj
rem gg3d22d's own list of resources, with the gun baker (tools\bake.js) where its self test sits
findstr /v /c:"web/selftest.js" ..\gg3d22d\src\app.rc > obj\ggbake.rc
echo 118 RCDATA "tools/bake.js">> obj\ggbake.rc
set "WHAT=%WHAT:pack=%"
rc /nologo /i ..\gg3d22d /fo obj\ggbake.res obj\ggbake.rc || (echo BUILD FAILED: ggbake & exit /b 1)
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /utf-8 /I..\gg3d22d\src /Foobj\ /Feobj\ggbake.exe ..\gg3d22d\src\main.cpp obj\ggbake.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib ole32.lib advapi32.lib shlwapi.lib ws2_32.lib bcrypt.lib dwmapi.lib uuid.lib || (echo BUILD FAILED: ggbake & exit /b 1)
for %%g in (%WHAT%) do (
  if defined GUNTEST start "" /d obj\bk\gg /wait /b /low "%~dp0obj\ggbake.exe" --selftest=big%%g || (type obj\bk\gg\test_results\selftest_big%%g.txt & echo BUILD FAILED: gg3d22d did not bake %%g & exit /b 1)
  if exist obj\bk\gg\obj\test_bake\output\%%g\frames.txt del /q obj\bk\gg\obj\test_bake\output\%%g\frames.txt
  start "" /d obj\bk\gg /wait /b /low "%~dp0obj\ggbake.exe" --selftest=%%g || (type obj\bk\gg\test_results\selftest_%%g.txt & echo BUILD FAILED: gg3d22d did not bake %%g & exit /b 1)
  type obj\bk\gg\test_results\selftest_%%g.txt
  if not exist obj\bk\gg\obj\test_bake\output\%%g\frames.txt (echo BUILD FAILED: gg3d22d did not bake %%g & exit /b 1)
)
if defined GUNTEST (echo Guns are done, only to look at & exit /b 0)
:gunpack
%CLT% /Foobj\ /Feobj\vmpack.exe tools\vmpack.cpp /link gdiplus.lib user32.lib || (echo BUILD FAILED: vmpack & exit /b 1)
obj\vmpack.exe || (echo BUILD FAILED: vmpack & exit /b 1)
:packs
if not exist obj\pack.raw goto packed
%CLT% /Foobj\ /Feobj\sprpack.exe tools\sprpack.cpp || (echo BUILD FAILED: sprpack & exit /b 1)
start "" /wait /b /low obj\sprpack.exe obj\pack.raw assets\soldier.bin 2450000 || (echo BUILD FAILED: sprpack & exit /b 1)
del /q obj\pack.raw
:packed
for %%m in (orange white) do if exist obj\pack_%%m.raw (
  %CLT% /Foobj\ /Feobj\sprpack.exe tools\sprpack.cpp || (echo BUILD FAILED: sprpack & exit /b 1)
  start "" /wait /b /low obj\sprpack.exe obj\pack_%%m.raw assets\%%m.bin 2850000 || (echo BUILD FAILED: sprpack & exit /b 1)
  del /q obj\pack_%%m.raw
)
if not exist obj\pack_masked.raw goto packed2
%CLT% /Foobj\ /Feobj\sprpack.exe tools\sprpack.cpp || (echo BUILD FAILED: sprpack & exit /b 1)
start "" /wait /b /low obj\sprpack.exe obj\pack_masked.raw assets\masked.bin 1950000 || (echo BUILD FAILED: sprpack & exit /b 1)
del /q obj\pack_masked.raw
:packed2
if not exist obj\pack_warden.raw goto packed3
%CLT% /Foobj\ /Feobj\sprpack.exe tools\sprpack.cpp || (echo BUILD FAILED: sprpack & exit /b 1)
start "" /wait /b /low obj\sprpack.exe obj\pack_warden.raw assets\warden.bin 2250000 || (echo BUILD FAILED: sprpack & exit /b 1)
del /q obj\pack_warden.raw
:packed3
if not exist obj\pack_enforcer.raw goto packed4
%CLT% /Foobj\ /Feobj\sprpack.exe tools\sprpack.cpp || (echo BUILD FAILED: sprpack & exit /b 1)
start "" /wait /b /low obj\sprpack.exe obj\pack_enforcer.raw assets\enforcer.bin 1900000 || (echo BUILD FAILED: sprpack & exit /b 1)
del /q obj\pack_enforcer.raw
:packed4
for %%m in (torso centipede spider rat bigrat dog) do if exist obj\pack_%%m.raw (
  %CLT% /Foobj\ /Feobj\sprpack.exe tools\sprpack.cpp || (echo BUILD FAILED: sprpack & exit /b 1)
  start "" /wait /b /low obj\sprpack.exe obj\pack_%%m.raw assets\%%m.bin 1700000 || (echo BUILD FAILED: sprpack & exit /b 1)
  del /q obj\pack_%%m.raw
)
if exist obj\pack_bones.raw (
  %CLT% /Foobj\ /Feobj\sprpack.exe tools\sprpack.cpp || (echo BUILD FAILED: sprpack & exit /b 1)
  start "" /wait /b /low obj\sprpack.exe obj\pack_bones.raw assets\bones.bin 2600000 || (echo BUILD FAILED: sprpack & exit /b 1)
  del /q obj\pack_bones.raw
)
if not exist obj\pack_burner.raw goto packed5
%CLT% /Foobj\ /Feobj\sprpack.exe tools\sprpack.cpp || (echo BUILD FAILED: sprpack & exit /b 1)
start "" /wait /b /low obj\sprpack.exe obj\pack_burner.raw assets\burner.bin 1500000 || (echo BUILD FAILED: sprpack & exit /b 1)
del /q obj\pack_burner.raw
:packed5
if not exist obj\pack_diver.raw goto packed6
%CLT% /Foobj\ /Feobj\sprpack.exe tools\sprpack.cpp || (echo BUILD FAILED: sprpack & exit /b 1)
start "" /wait /b /low obj\sprpack.exe obj\pack_diver.raw assets\diver.bin 1700000 || (echo BUILD FAILED: sprpack & exit /b 1)
del /q obj\pack_diver.raw
:packed6
if not exist src\main.cpp (echo no src\main.cpp yet & exit /b 1)
if not exist assets\soldier.bin (echo BUILD FAILED: assets\soldier.bin missing & exit /b 1)
for %%m in (masked warden enforcer orange white torso centipede spider burner diver rat bigrat dog bones) do if not exist assets\%%m.bin (echo BUILD FAILED: assets\%%m.bin missing & exit /b 1)
if not exist assets\guns.bin (echo BUILD FAILED: assets\guns.bin missing & exit /b 1)
if not exist assets\icons.bin (echo BUILD FAILED: assets\icons.bin missing & exit /b 1)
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
where cl >nul 2>nul || goto gcc
echo Building with Visual C++
rc /nologo /i . /fo obj\app.res src\app.rc || (echo BUILD FAILED: resources & exit /b 1)
%CLT% /Ivkheaders /Foobj\ /Feobj\%N%.exe src\main.cpp obj\app.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib advapi32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
windres -O coff -o obj\app.o src\app.rc || (echo BUILD FAILED: resources & exit /b 1)
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o obj/%N%.exe src/main.cpp obj/app.o -lwinmm -lgdi32 -luser32 -ladvapi32
goto done
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if not "%errorlevel%"=="0" (echo BUILD FAILED & exit /b 1)
rem linked in obj\ first, so a copy of the game left running doesn't block the build
copy /y obj\%N%.exe %N%.exe >nul 2>nul || echo note: %N%.exe is in use, only the prebuilt was updated
copy /y obj\%N%.exe %N%_prebuilt.exe >nul || (echo BUILD FAILED: could not copy %N%_prebuilt.exe & exit /b 1)
for %%f in (%N%_prebuilt.exe) do echo PREBUILT SIZE %%~zf
rem Self-test, only when obj\autotest exists: a word a line, each a run of the hidden, muted game. Pictures end up in obj\sheet_*.png, four to a sheet
if not exist obj\autotest goto ok
echo Self-test
del /q obj\t_*.bmp obj\sheet_t*.png 2>nul
for /f "usebackq" %%m in ("obj\autotest") do (
  start "" /wait /b /low obj\%N%.exe --test %%m --log t_%%m.log
  findstr /c:"validation" /c:"TEST" /c:"FATAL" obj\t_%%m.log
)
powershell -NoProfile -ExecutionPolicy Bypass -Command "Add-Type -AssemblyName System.Drawing; Get-ChildItem 'obj\t_*.bmp' | Group-Object { $_.BaseName -replace '_\d+$','' } | ForEach-Object { $f=@($_.Group | Sort-Object { $_.Name.Length }, Name); for($i=0;$i -lt $f.Count;$i+=4){ $s=New-Object Drawing.Bitmap 1920,1080; $g=[Drawing.Graphics]::FromImage($s); $g.InterpolationMode='NearestNeighbor'; for($j=0;$j -lt 4 -and $i+$j -lt $f.Count;$j++){ $b=[Drawing.Image]::FromFile($f[$i+$j].FullName); if($b.Width -gt 1200){ $b.Save((Join-Path (Get-Location) ('obj\big_{0}.png' -f $f[$i+$j].BaseName)),[Drawing.Imaging.ImageFormat]::Png) }; $g.DrawImage($b,960*($j %% 2),540*[int][Math]::Floor($j/2),960,540); $b.Dispose() }; $g.Dispose(); $s.Save((Join-Path (Get-Location) ('obj\sheet_{0}_{1:d2}.png' -f $_.Name,($i/4))),[Drawing.Imaging.ImageFormat]::Png); $s.Dispose() } }; Remove-Item 'obj\t_*.bmp'"
rem For changes that must not change the look: pictures from before them in obj\before\ get compared with the new ones
if exist obj\before\*.png powershell -NoProfile -ExecutionPolicy Bypass -File tools\compare.ps1
rem The word reel films somebody playing (src\reel.h). It has to stay under 20 MB, so how many bits a second it gets depends on how long it is
if not exist obj\reel.raw goto noreel
where ffmpeg >nul 2>nul || (echo note: no ffmpeg, no video & goto noreel)
if not exist trailer mkdir trailer
set "REELK=1000"
if exist obj\reel_rate.cmd call obj\reel_rate.cmd
set "RI=-y -loglevel error -f rawvideo -pix_fmt rgb24 -s 480x270 -r 60 -i obj\reel.raw -i obj\reel.wav"
set "RX=-vf scale=960:540:flags=neighbor:out_color_matrix=bt709,setsar=1,format=yuv420p -c:v libx264 -preset slower -b:v %REELK%k -maxrate 6000k -bufsize 9000k -threads 8 -colorspace bt709 -color_primaries bt709 -color_trc bt709 -passlogfile obj\reel-pass"
start "" /wait /b /low ffmpeg %RI% %RX% -pass 1 -an -f null - || (echo BUILD FAILED: reel & exit /b 1)
start "" /wait /b /low ffmpeg %RI% %RX% -pass 2 -c:a aac -b:a 96k -movflags +faststart trailer\%N%_gameplay.mp4 || (echo BUILD FAILED: reel & exit /b 1)
del /q obj\reel.raw obj\sheet_reel*.png 2>nul
ffmpeg -y -loglevel error -i trailer\%N%_gameplay.mp4 -vf "fps=1.5,scale=480:-1,tile=4x6" -fps_mode vfr obj\sheet_reel_%%02d.png
ffmpeg -y -loglevel error -i trailer\%N%_gameplay.mp4 -filter_complex "[0:a]showwavespic=s=1600x300" -frames:v 1 obj\sheet_reelsound.png
ffprobe -v error -show_entries format=duration,size -show_entries stream=codec_name,width,height -of default=nw=1 trailer\%N%_gameplay.mp4
:noreel
rem The word trailer films the game (src\trailer.h). ffmpeg puts the GGSoft intro in front of it: 8 s of tape, then 12 s of game
if not exist obj\trailer.raw goto ok
where ffmpeg >nul 2>nul || (echo note: no ffmpeg, no trailer & goto ok)
if not exist trailer mkdir trailer
set "TV=[0:v]trim=end=8,setpts=PTS-STARTPTS,fps=60,scale=1440:1080:flags=bicubic,pad=1920:1080:240:0,setsar=1,format=yuv420p[a];[1:v]scale=1920:1080:flags=neighbor:out_color_matrix=bt709,setsar=1,format=yuv420p[b];[0:a]atrim=end=8,asetpts=PTS-STARTPTS,aresample=48000[c];[2:a]aresample=48000[d];[a][c][b][d]concat=n=2:v=1:a=1[v][s]"
set "TI=-y -loglevel error -i ..\logo\intro\ggsoft-vhs.mp4 -f rawvideo -pix_fmt rgb24 -s 960x540 -r 60 -i obj\trailer.raw -i obj\trailer.wav"
set "TX=-c:v libx264 -preset slow -b:v 6200k -maxrate 16000k -bufsize 16000k -threads 8 -colorspace bt709 -color_primaries bt709 -color_trc bt709 -passlogfile obj\trailer-pass"
start "" /wait /b /low ffmpeg %TI% -filter_complex "%TV%" -map "[v]" -map "[s]" %TX% -pass 1 -f null - || (echo BUILD FAILED: trailer & exit /b 1)
start "" /wait /b /low ffmpeg %TI% -filter_complex "%TV%" -map "[v]" -map "[s]" %TX% -pass 2 -c:a aac -b:a 192k -movflags +faststart trailer\%N%_trailer.mp4 || (echo BUILD FAILED: trailer & exit /b 1)
del /q obj\trailer.raw obj\sheet_film*.png 2>nul
ffmpeg -y -loglevel error -ss 7.6 -i trailer\%N%_trailer.mp4 -vf "select='not(mod(n,8))',scale=480:-1,tile=4x6" -fps_mode vfr obj\sheet_film_%%02d.png
ffmpeg -y -loglevel error -i trailer\%N%_trailer.mp4 -filter_complex "[0:a]showwavespic=s=1600x300" -frames:v 1 obj\sheet_filmsound.png
ffprobe -v error -show_entries format=duration,size -show_entries stream=codec_name,width,height -of default=nw=1 trailer\%N%_trailer.mp4
:ok
echo BUILD OK
exit /b 0
