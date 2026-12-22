@echo off
rem Builds cards.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj
if not exist assets mkdir assets
rem The card pack comes out of uploads\ once; tools\bake.cpp turns its three color sheets into src\art.inc
if not exist assets\pack if exist uploads\retrograde-cards-48x64-v1-0-0.zip powershell -NoProfile -Command "Expand-Archive -Force -LiteralPath 'uploads\retrograde-cards-48x64-v1-0-0.zip' -DestinationPath 'assets\pack'"
if not exist src\art.inc if not exist assets\pack (echo BUILD FAILED: the cards are missing. Put retrograde-cards-48x64-v1-0-0.zip in uploads\ - see README.txt & exit /b 1)
if not exist src\font_determination.inc powershell -NoProfile -Command "[IO.File]::WriteAllText('src\font_determination.inc', ([IO.File]::ReadAllBytes('assets\determination.ttf') -join ','))"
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
if exist src\art.inc goto msvcgame
cl /nologo /std:c++17 /O2 /EHsc /W3 /wd4244 /wd4267 /wd4996 /Foobj\ /Feobj\bake.exe tools\bake.cpp >obj\bake_build.txt || (type obj\bake_build.txt & echo BUILD FAILED: the art baker did not compile & exit /b 1)
obj\bake.exe || (echo BUILD FAILED: art bake & exit /b 1)
:msvcgame
if exist cards.exe del cards.exe
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Isrc /Foobj\ /Fecards.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
goto done
:gcc
where g++ >nul 2>nul || (echo BUILD FAILED: no C++ compiler found. Install Visual Studio Build Tools or MinGW-w64 & exit /b 1)
echo Building with g++
if exist src\art.inc goto gccgame
g++ -std=c++17 -O2 -w -o obj\bake.exe tools\bake.cpp -lole32 -loleaut32 -luuid -lwindowscodecs || (echo BUILD FAILED: the art baker did not compile & exit /b 1)
obj\bake.exe || (echo BUILD FAILED: art bake & exit /b 1)
:gccgame
if exist cards.exe del cards.exe
g++ -std=c++17 -O2 -w -static -mwindows -Ivkheaders -Isrc -o cards.exe src\main.cpp -luser32 -lgdi32 -lwinmm || (echo BUILD FAILED & exit /b 1)
:done
if not exist cards.exe (echo BUILD FAILED: no cards.exe & exit /b 1)
copy /y cards.exe cards_prebuilt.exe >nul || (echo BUILD FAILED: could not copy to cards_prebuilt.exe & exit /b 1)
rem 100 FreeCell deals in every tier, in eight low priority parts; put the word run in obj\freecell for it
if exist obj\freecell findstr /b "run" obj\freecell >nul && (
  if exist test_results\log_free*.txt del test_results\log_free*.txt
  powershell -NoProfile -Command "'cores: ' + $env:NUMBER_OF_PROCESSORS; $p = '00','01','10','11','20','21','30','31' | %% { $q = Start-Process '%~dp0cards.exe' ('--test free' + $_) -PassThru; $q.PriorityClass = 'BelowNormal'; $q }; $p | Wait-Process -Timeout 230 -ErrorAction SilentlyContinue; $p | ? { !$_.HasExited } | %% { 'TIMED OUT'; $_.Kill() }; Get-ChildItem test_results\log_free*.txt | %% { Get-Content $_ }"
  goto ok
)
if exist obj\autotest (
  rem developer self test: independent parts, all at once
  if exist test_results\log_*.txt del test_results\log_*.txt
  powershell -NoProfile -Command "$p = 'shots','modes','dev0','dev1','fuzz','solve0','solve1','solve2','solve3','window' | %% { Start-Process '%~dp0cards.exe' ('--test ' + $_) -PassThru }; $p | Wait-Process -Timeout 75 -ErrorAction SilentlyContinue; $p | ? { !$_.HasExited } | %% { 'TIMED OUT'; $_.Kill() }; Get-ChildItem test_results\log_*.txt | %% { '== ' + $_.Name; Get-Content $_ }"
)
:ok
echo BUILD OK
exit /b 0
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
