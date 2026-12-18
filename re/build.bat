@echo off
rem Builds re.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem There are no shaders: the PS1 GPU is emulated in software and Vulkan only presents the finished picture.
setlocal
cd /d "%~dp0"
rem Khronos' Vulkan headers are vendored in vkheaders\ (first build copies them from ..\murk when missing)
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
rem The UI font (Determination) is baked into the exe as the byte list src\font_determination.inc
if not exist assets mkdir assets
if not exist assets\determination.ttf if exist ..\mindfuck-sp\assets\determination.ttf copy /y ..\mindfuck-sp\assets\determination.ttf assets\determination.ttf >nul
if exist assets\determination.ttf if not exist src\font_determination.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\determination.ttf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_determination.inc', $s.ToString())"
if not exist src\font_determination.inc echo 0, > src\font_determination.inc
rem The in-game font (goochie's atwriter.ttf: the typewriter face for play mode) is baked in the same way
if not exist assets\atwriter.ttf if exist uploads\atwriter.ttf copy /y uploads\atwriter.ttf assets\atwriter.ttf >nul
if exist assets\atwriter.ttf if not exist src\font_atwriter.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\atwriter.ttf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_atwriter.inc', $s.ToString())"
if not exist src\font_atwriter.inc echo 0, > src\font_atwriter.inc
rem The sample scene is baked in too, so the exe alone can recreate scenes\sample.scn when it is missing
powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('scenes\sample.scn'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\sample_scn.inc', $s.ToString())"
if not exist src\sample_scn.inc echo 0, > src\sample_scn.inc
rem Split zips goochie uploads (name.zip.001, .002, ...) are joined and unpacked into obj\unpack\<name> once
for %%z in (uploads\*.zip.001) do if not exist "obj\unpack\%%~nz\.unpacked" (
  if not exist obj mkdir obj
  powershell -NoProfile -Command "$p='%%z'; $base=$p.Substring(0,$p.Length-4); $parts=Get-ChildItem ($base+'.*') | Sort-Object Name; $out='obj\'+[IO.Path]::GetFileName($base); $fs=[IO.File]::Create($out); foreach($f in $parts){ $b=[IO.File]::ReadAllBytes($f.FullName); $fs.Write($b,0,$b.Length) }; $fs.Close(); $dst='obj\unpack\'+[IO.Path]::GetFileNameWithoutExtension($base); Expand-Archive -Force $out $dst; Get-ChildItem -Recurse $dst -Filter *.zip | ForEach-Object { Expand-Archive -Force $_.FullName (Join-Path $_.DirectoryName $_.BaseName); Remove-Item $_.FullName }; Set-Content ($dst+'\.unpacked') 'ok'; Get-ChildItem -Recurse $dst | Where-Object { -not $_.PSIsContainer } | ForEach-Object { '{0,10} {1}' -f $_.Length, $_.FullName.Substring((Resolve-Path $dst).Path.Length) } | Set-Content ($dst+'\.list.txt')"
)
rem Plain zips goochie uploads (name.zip) are unpacked the same way, once
for %%z in (uploads\*.zip) do if not exist "obj\unpack\%%~nz\.unpacked" (
  if not exist obj mkdir obj
  powershell -NoProfile -Command "$dst='obj\unpack\%%~nz'; Expand-Archive -Force '%%z' $dst; Set-Content ($dst+'\.unpacked') 'ok'; Get-ChildItem -Recurse $dst | Where-Object { -not $_.PSIsContainer } | ForEach-Object { '{0,10} {1}' -f $_.Length, $_.FullName.Substring((Resolve-Path $dst).Path.Length) } | Set-Content ($dst+'\.list.txt')"
)
rem Asset packs stay OUTSIDE the exe: every models\ and textures\ folder found in an unpacked pack is copied next to re.exe
rem (missing or changed files only). The game reads them from there at run time.
if exist obj\unpack powershell -NoProfile -Command "Get-ChildItem obj\unpack -Recurse -Directory | Where-Object { $_.Name -eq 'models' -or $_.Name -eq 'textures' } | ForEach-Object { $d=$_.Name.ToLower(); New-Item -ItemType Directory -Force $d | Out-Null; Get-ChildItem $_.FullName -File | ForEach-Object { $t=Join-Path $d $_.Name; if(-not (Test-Path $t) -or (Get-Item $t).Length -ne $_.Length){ Copy-Item $_.FullName $t } } }"
rem The skull both monsters wear: StarkCrafts' PSX bone skull from goochie's zip (obj + mtl + the 128px texture, as they come)
set "SKD=obj\unpack\PSX_BoneSkull_byStarkCrafts\PSX_BoneSkull"
if exist "%SKD%\PSX_BoneSkull.obj" (
  if not exist models mkdir models
  if not exist models\PSX_BoneSkull.obj copy /y "%SKD%\PSX_BoneSkull.obj" models\PSX_BoneSkull.obj >nul
  if not exist models\PSX_BoneSkull.mtl copy /y "%SKD%\PSX_BoneSkull.mtl" models\PSX_BoneSkull.mtl >nul
  if not exist models\BoneSkull_128px.png copy /y "%SKD%\BoneSkull_128px.png" models\BoneSkull_128px.png >nul
  rem (an earlier build copied it as PSX_BoneSkull.png; the loader now finds it under its own name like it will on any PC)
  if exist models\PSX_BoneSkull.png del models\PSX_BoneSkull.png
)
rem (the earlier skull, no longer worn) goes next to the exe in models\, read at run time like the props
if exist uploads\low_poly_human_skull.glb if not exist models\low_poly_human_skull.glb (
  if not exist models mkdir models
  copy /y uploads\low_poly_human_skull.glb models\low_poly_human_skull.glb >nul
)
rem the handgun model, read at run time from models\ like the props
if exist uploads\psx_old_colt_1911.glb if not exist models\psx_old_colt_1911.glb (
  if not exist models mkdir models
  copy /y uploads\psx_old_colt_1911.glb models\psx_old_colt_1911.glb >nul
)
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
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Fere.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib ole32.lib windowscodecs.lib comdlg32.lib uuid.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o re.exe src/main.cpp -luser32 -lgdi32 -lshell32 -lole32 -lwindowscodecs -lcomdlg32 -luuid -lwinmm
goto done
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
copy /y re.exe re_prebuilt.exe >nul || (echo BUILD FAILED: could not copy re_prebuilt.exe & exit /b 1)
rem Developer self test: only runs when obj\autotest exists (obj\ is never committed). Bakes the sample scene and renders frames into test_results\.
if exist obj\autotest (
  .\re.exe --shots scenes\sample.scn
  type test_results\log.txt
)
echo BUILD OK
exit /b 0
