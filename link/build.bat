@echo off
rem Builds link.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
if not exist vkheaders\vulkan\vulkan_core.h xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist obj mkdir obj
rem The two art packs come out of uploads\ once. Their license allows use in a game but not passing the files on,
rem so uploads\, assets\ and the baked src\art.inc are all in .gitignore.
if not exist assets mkdir assets
if not exist assets\zink if exist uploads\Legend_of_Zink_Asset_Pack.zip powershell -NoProfile -Command "Expand-Archive -Force -LiteralPath 'uploads\Legend_of_Zink_Asset_Pack.zip' -DestinationPath 'assets\zink'"
if not exist assets\ice if exist uploads\LOZ_Ice_Zone_Update.zip powershell -NoProfile -Command "Expand-Archive -Force -LiteralPath 'uploads\LOZ_Ice_Zone_Update.zip' -DestinationPath 'assets\ice'"
for %%z in (8bitadventure RPG_fantasy_tilesets gb_assets gameboys_march_2k18 200_GB_Zelda-Style_-_Tileset__Sprites_16x16 Ages_Past_-_Land__Sea Ages_Past_-_Land__Sea_GBS_Optimizations GBStudioBasicTiles Meus_Tiles Unity_Black_White) do if not exist assets\%%z if exist uploads\%%z.zip powershell -NoProfile -Command "Expand-Archive -Force -LiteralPath 'uploads\%%z.zip' -DestinationPath 'assets\%%z'"
rem one file in there has a letter in its name that plain file functions trip over
if exist assets\Meus_Tiles if not exist assets\Meus_Tiles\untitled3.png powershell -NoProfile -Command "Get-ChildItem 'assets\Meus_Tiles\sem*.png' | Select-Object -First 1 | ForEach-Object { [IO.File]::Copy($_.FullName, (Join-Path $_.DirectoryName 'untitled3.png')) }"
rem the one .rar: the tar that comes with Windows 10 and later reads those
if not exist assets\GB_Adventure_Environment_-_Demo if exist uploads\GB_Adventure_Environment_-_Demo.rar (
  mkdir assets\GB_Adventure_Environment_-_Demo
  "%SystemRoot%\System32\tar.exe" -xf uploads\GB_Adventure_Environment_-_Demo.rar -C assets\GB_Adventure_Environment_-_Demo || (rmdir assets\GB_Adventure_Environment_-_Demo & echo NOTE: could not unpack the .rar)
)
set "PACKS="
if exist assets\zink if exist assets\ice if exist uploads\frames_1-bit.png if exist uploads\Zeldadx.fon set "PACKS=1"
if not defined PACKS if not exist src\art.inc (echo BUILD FAILED: the art is missing. Put the two asset pack zips, frames_1-bit.png and Zeldadx.fon in uploads\ - see README.txt & exit /b 1)
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.0 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
:compiler
if not exist src\spv\blit.vert.inc (echo BUILD FAILED: src\spv is missing and no glslc was found & exit /b 1)
set "REGEN="
if exist obj\regen_world_from_scratch set "REGEN=--world"
if not exist data\world.txt set "REGEN=--world"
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
if not defined PACKS goto msvcgame
if exist obj\look_only cl /nologo /std:c++17 /O2 /EHsc /W3 /wd4244 /wd4267 /wd4996 /Foobj\ /Feobj\look.exe tools\look.cpp >obj\look_build.txt && obj\look.exe
if exist obj\look_only (type obj\look_build.txt & del obj\look_only & echo LOOKED ONLY, nothing built & exit /b 1)
cl /nologo /std:c++17 /O2 /EHsc /W3 /wd4244 /wd4267 /wd4996 /Foobj\ /Feobj\bake.exe tools\bake.cpp >obj\bake_build.txt || (type obj\bake_build.txt & echo BUILD FAILED: the art baker did not compile & exit /b 1)
obj\bake.exe %REGEN% || (echo BUILD FAILED: art bake & exit /b 1)
if exist obj\paint_only (echo PAINTED ONLY, see test_results\beauty_*.png & exit /b 1)
:msvcgame
call :world || exit /b 1
if exist link.exe del link.exe
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Isrc /Foobj\ /Felink.exe src\main.cpp /link /SUBSYSTEM:WINDOWS /MAP:obj\link.map user32.lib gdi32.lib winmm.lib
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
goto done
:gcc
where g++ >nul 2>nul || (echo BUILD FAILED: no C++ compiler found. Install Visual Studio Build Tools or MinGW-w64 & exit /b 1)
echo Building with g++
if not defined PACKS goto gccgame
g++ -std=c++17 -O2 -w -o obj\bake.exe tools\bake.cpp -lole32 -loleaut32 -luuid -lwindowscodecs || (echo BUILD FAILED: the art baker did not compile & exit /b 1)
obj\bake.exe %REGEN% || (echo BUILD FAILED: art bake & exit /b 1)
:gccgame
call :world || exit /b 1
if exist link.exe del link.exe
g++ -std=c++17 -O2 -w -static -mwindows -Ivkheaders -Isrc -o link.exe src\main.cpp -luser32 -lgdi32 -lwinmm || (echo BUILD FAILED & exit /b 1)
:done
if not exist link.exe (echo BUILD FAILED: no link.exe & exit /b 1)
copy /y link.exe link_prebuilt.exe >nul || (echo BUILD FAILED: could not copy to link_prebuilt.exe & exit /b 1)
if exist obj\autotest (
  rem developer self test, five independent parts at once. The full path matters: plain link.exe can be Microsoft's linker
  if exist test_results\log_*.txt del test_results\log_*.txt
  powershell -NoProfile -Command "$p = 'world','play','items','isle','rooms','kinds','edit','fuzz','mash','hops','tune','window' | %% { Start-Process '%~dp0link.exe' ('--shots ' + $_) -PassThru }; $p | Wait-Process -Timeout 120 -ErrorAction SilentlyContinue; $p | ? { !$_.HasExited } | %% { 'TIMED OUT'; $_.Kill() }; Get-ChildItem test_results\log_*.txt | %% { '== ' + $_.Name; Get-Content $_ | ? { $_ -notmatch '^ok     |^ok     and' } }"
)
echo BUILD OK
exit /b 0
:world
rem the built-in world is data\world.txt; copy a link_world.txt saved by the editor over it to make that the built-in one
if not exist data\world.txt (echo BUILD FAILED: data\world.txt is missing & exit /b 1)
powershell -NoProfile -Command "[IO.File]::WriteAllText('src\world.inc', ([IO.File]::ReadAllBytes('data\world.txt') -join ','))" || (echo BUILD FAILED: could not embed the world & exit /b 1)
exit /b 0
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
