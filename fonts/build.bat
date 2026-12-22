@echo off
rem Builds fontsmith.exe (makes the fonts) and fontfx.exe (makes the effect previews, shaders and effects.html), runs both
rem and checks the results. The fonts are only regenerated when their sources are newer than manifest.tsv.
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj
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
set "CF=/nologo /std:c++17 /O2 /fp:fast /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Foobj\"
cl %CF% /Fefontsmith.exe src\main.cpp || goto bad
cl %CF% /Fefontfx.exe src\fontfx.cpp || goto bad
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -pthread -o fontsmith.exe src/main.cpp || goto bad
g++ -std=c++17 -O2 -static -pthread -o fontfx.exe src/fontfx.cpp || goto bad
goto done
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:bad
echo BUILD FAILED
exit /b 1
:done
copy /y fontsmith.exe fontsmith_prebuilt.exe >nul || (echo BUILD FAILED: could not copy fontsmith_prebuilt.exe & exit /b 1)
copy /y fontfx.exe fontfx_prebuilt.exe >nul || (echo BUILD FAILED: could not copy fontfx_prebuilt.exe & exit /b 1)
powershell -NoProfile -Command "$m=Get-Item manifest.tsv -ErrorAction SilentlyContinue; $s=Get-Item src\main.cpp,src\styles.h,src\styles2.h,src\skeletons.h,src\alternates.h,src\alternates2.h,src\glyphs.h,src\bitmaps.h,src\geom.h,src\ttf.h,tools\specimen.ps1 | Sort-Object LastWriteTime | Select-Object -Last 1; if ($m -and $m.LastWriteTime -gt $s.LastWriteTime) { exit 0 }; exit 1"
if not errorlevel 1 (echo Fonts are up to date & goto effects)
echo Generating fonts
"%~dp0fontsmith.exe" || (echo BUILD FAILED: font generation & exit /b 1)
echo Checking fonts with Windows and drawing specimens
powershell -NoProfile -ExecutionPolicy Bypass -File tools\specimen.ps1 "%CD%" || (del manifest.tsv & echo BUILD FAILED: a font did not load & exit /b 1)
:effects
echo Drawing effects
"%~dp0fontfx.exe" || (echo BUILD FAILED: effects & exit /b 1)
powershell -NoProfile -ExecutionPolicy Bypass -File tools\fxcheck.ps1 || (echo BUILD FAILED: effects check & exit /b 1)
echo BUILD OK
exit /b 0
