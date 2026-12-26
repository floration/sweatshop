@echo off
rem Builds ggeocities.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
setlocal
cd /d "%~dp0"
if not exist assets\fonts mkdir assets\fonts
if not exist obj mkdir obj
rem Lettering comes from the 260 original fonts in ..\fonts. Copies are kept here so this folder builds on its own.
set "FONTS=Hardpoint Runecarver Elderglyph Grimoire ArcaneSigil Cryptwick Dragonscale Starlane Ionframe Stitchface Bloodletter Voidrunner Nightcrawl NebulaSoft QuasarGrid Clawmark Telemetry ExoPanel Glitchmarket Synthskin Megacorp Chromejack BlackIce ApexLine BouncyCastle Tangram Toybox Jellybean Gumdrop NitroBurst InsertCoin HiScore GameOver SaloonDoor CommonGround WantedPoster VelvetRope Postmark SodaFountain CastIron NeonDiner FreshPaint Marshmallow Dumpling Chrysanthemum JazzCellar Skyscraper RevolvingDoor TightSqueeze MidnightRevue Heartstrings TallBit NameTile FlatBit PotatoStamp CutPaper TornPaper HighNoon DearFriend CrossStitch Thornbush VarsityBlock Lollipop KowloonRain Blueprint PokerChip GrandLobby Kingsmark"
for %%f in (%FONTS%) do if not exist "assets\fonts\%%f.ttf" for /d %%d in (..\fonts\ttf\*) do if exist "%%d\%%f-Bold.ttf" copy /y "%%d\%%f-Bold.ttf" "assets\fonts\%%f.ttf" >nul
if not exist assets\fonts\Determination.ttf copy /y ..\ggtexture\assets\determination.ttf assets\fonts\Determination.ttf >nul
rem Newsprint alone weighed 640 KB, so it was dropped
if exist assets\fonts\Newsprint.ttf del /q assets\fonts\Newsprint.ttf
break > obj\fonts.rc
for %%f in (%FONTS% Determination) do echo %%f RCDATA "obj/fonts/%%f.z">> obj\fonts.rc
for %%f in (%FONTS% Determination) do if not exist "assets\fonts\%%f.ttf" echo MISSING FONT %%f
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
call :unlock ggeocities.exe
rem the fonts are squeezed first, or the exe would be too big to send around
cl /nologo /O1 /MT /EHsc /D_CRT_SECURE_NO_WARNINGS /Foobj\pack.obj /Feobj\pack.exe src\pack.cpp || goto done
obj\pack.exe || goto done
rc /nologo /i . /fo obj\fonts.res obj\fonts.rc || goto done
cl /nologo /std:c++17 /O2 /Ob1 /Gw /fp:fast /MT /EHsc /W3 /utf-8 /wd4244 /wd4305 /wd4267 /wd4838 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Isrc /Foobj\ /Feggeocities.exe src\main.cpp obj\fonts.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib winmm.lib advapi32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
call :unlock ggeocities.exe
g++ -O1 -static -o obj\pack.exe src/pack.cpp || goto done
obj\pack.exe || goto done
windres -I . obj\fonts.rc -O coff -o obj\fonts.res || goto done
g++ -std=c++17 -O2 -static -mwindows -Isrc -o ggeocities.exe src/main.cpp obj\fonts.res -lgdi32 -luser32 -lshell32 -lwinmm -ladvapi32
goto done
:unlock
rem a running copy keeps its exe locked, but Windows still lets it be renamed
if not exist "%~1" exit /b 0
del /q "%~1" >nul 2>nul
if exist "%~1" move /y "%~1" "obj\%~n1.running%RANDOM%.exe" >nul 2>nul
exit /b 0
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
if not exist ggeocities.exe (echo BUILD FAILED: no ggeocities.exe & exit /b 1)
rem Developer self test: only when obj\autotest exists (obj\ is never committed). No window; pictures and a log go to test_results\.
if not exist obj\autotest goto ship
start "" /wait /low ggeocities.exe --test
if errorlevel 1 echo THE SELF TEST REPORTED A FAILURE
type test_results\test.log
:ship
call :unlock ggeocities_prebuilt.exe
copy /y ggeocities.exe ggeocities_prebuilt.exe >nul || (echo BUILD FAILED: could not copy ggeocities_prebuilt.exe & exit /b 1)
for %%s in (ggeocities_prebuilt.exe) do echo PREBUILT SIZE %%~zs bytes
echo BUILD OK
exit /b 0
