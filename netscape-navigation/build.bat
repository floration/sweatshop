@echo off
rem Builds doorways97.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj
rem Concept pictures only, nothing of it is in the game: with the word shoot in obj\autotest, Blender films the fighters of Mortal Kombover.
rem The people are Microsoft's Rocketbox avatars (MIT license), fetched into obj\rocketbox, which is never committed.
if exist obj\autotest findstr /c:"shoot" obj\autotest >nul && (call :shoot & exit /b)
if not exist src\spv mkdir src\spv
if not exist src\geo mkdir src\geo
if not exist assets\fonts mkdir assets\fonts
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\beamr\vkheaders xcopy /e /i /q /y ..\beamr\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
rem The picture generator is ggeocities. A copy is kept in src\geo so this folder builds on its own; delete src\geo to take the newest one.
set "TAKE="
if not exist src\geo\iconroll.h set "TAKE=1"
for %%f in (base bgs2 clip clip2 clip3 digicam digidata digipeople digiprops digirender digiroll digiscene draw fills2 gen gif icondata icons kinds2 motifs renders saverdata saverroll savers savers2 sig sigdata smiledata smileroll smilescenes smiley solid solids2 styles styles2 styles3 winbgs iconroll) do if defined TAKE copy /y ..\ggeocities\src\%%f.h src\geo\%%f.h >nul
if not exist src\geo\asciiart.h if exist ..\ggeocities\src\asciiart.h copy /y ..\ggeocities\src\asciiart.h src\geo\asciiart.h >nul
if not exist src\geo\gen.h (echo BUILD FAILED: src\geo is missing & exit /b 1)
rem Its lettering fonts. WantedPoster and Postmark (580 KB) are left out to keep the exe small.
set "FONTS=Hardpoint Runecarver Elderglyph Grimoire ArcaneSigil Cryptwick Dragonscale Starlane Ionframe Stitchface Bloodletter Voidrunner Nightcrawl NebulaSoft QuasarGrid Clawmark Telemetry ExoPanel Glitchmarket Synthskin Megacorp Chromejack BlackIce ApexLine BouncyCastle Tangram Toybox Jellybean Gumdrop NitroBurst InsertCoin HiScore GameOver SaloonDoor CommonGround VelvetRope SodaFountain CastIron NeonDiner FreshPaint Marshmallow Dumpling Chrysanthemum JazzCellar Skyscraper RevolvingDoor TightSqueeze MidnightRevue Heartstrings TallBit NameTile FlatBit PotatoStamp CutPaper TornPaper HighNoon DearFriend CrossStitch Thornbush VarsityBlock Lollipop KowloonRain Blueprint PokerChip GrandLobby Kingsmark"
for %%f in (%FONTS%) do if not exist "assets\fonts\%%f.ttf" copy /y "..\ggeocities\assets\fonts\%%f.ttf" "assets\fonts\%%f.ttf" >nul
for %%f in (%FONTS%) do if not exist "assets\fonts\%%f.ttf" echo MISSING FONT %%f
rem The font of World Leaders, out of the zip it came in.
if not exist assets\dos\*.ttf powershell -NoProfile -ExecutionPolicy Bypass -File tools\dosfont.ps1 || (echo BUILD FAILED: no DOS font & exit /b 1)
rem Fonts and the long texts in web\ go into the exe deflated, which saves 2 MB.
powershell -NoProfile -ExecutionPolicy Bypass -File tools\pack.ps1 "%FONTS%" || (echo BUILD FAILED: could not pack the fonts and texts & exit /b 1)
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
rem These two run once per window size and call the same functions in many places. -O copies them into every one of those, 100 KB of it,
rem so they get only the optimizations that make code smaller.
for %%d in ("%GLSLC%") do set "SDKBIN=%%~dpd"
set "SMALLER=--strip-debug --eliminate-dead-functions --eliminate-local-single-block --eliminate-local-single-store --ssa-rewrite --ccp --simplify-instructions --redundancy-elimination --eliminate-dead-code-aggressive --cfg-cleanup --compact-ids"
for %%f in (shaders\crt_bake.frag shaders\crt_bakeglass.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -O0 -o "obj\%%~nf.spv" "%%f" || goto shaderfail
  "%SDKBIN%spirv-opt.exe" --target-env=vulkan1.3 %SMALLER% "obj\%%~nf.spv" -o "obj\%%~nf.small.spv" || goto shaderfail
  powershell -NoProfile -Command "$b = [IO.File]::ReadAllBytes('obj\%%~nf.small.spv'); $w = for ($i = 0; $i -lt $b.Length; $i += 4) { [BitConverter]::ToUInt32($b, $i) }; [IO.File]::WriteAllText('src\spv\%%~nxf.inc', '{' + ($w -join ',') + '}')" || goto shaderfail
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
rem The music: tools\midimaker packs every .mid file in music\. With the word music in obj\autotest it writes them again first.
cl /nologo /std:c++17 /O1 /EHsc /MT /W3 /utf-8 /wd4244 /wd4267 /wd4996 /Foobj\ /Feobj\midimaker.exe tools\midimaker.cpp || goto done
call :music || goto done
echo Building with Visual C++
call :unlock doorways97.exe
rc /nologo /i . /fo obj\fonts.res obj\fonts.rc || goto done
cl /nologo /std:c++17 /O2 /Ob1 /Gw /bigobj /fp:fast /MT /EHsc /W3 /utf-8 /wd4244 /wd4305 /wd4267 /wd4838 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Isrc /Ivkheaders /Foobj\ /Fedoorways97.exe src\main.cpp obj\fonts.res /link /MAP:obj\doorways97.map /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib winmm.lib ole32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
g++ -std=c++17 -O1 -static -o obj\midimaker.exe tools\midimaker.cpp || goto done
call :music || goto done
echo Building with g++
call :unlock doorways97.exe
windres -I . obj\fonts.rc -O coff -o obj\fonts.res || goto done
g++ -std=c++17 -O2 -static -mwindows -Isrc -Ivkheaders -o doorways97.exe src/main.cpp obj\fonts.res -lgdi32 -luser32 -lshell32 -lwinmm -lole32
goto done
:music
if exist obj\autotest findstr /c:"music" obj\autotest >nul && obj\midimaker.exe make
obj\midimaker.exe pack || exit /b 1
powershell -NoProfile -ExecutionPolicy Bypass -File tools\pack.ps1 -music
exit /b %errorlevel%
:shoot
set "SCRIPT=kombover_shoot"
findstr /c:"look" obj\autotest >nul && set "SCRIPT=kombover_look"
start "" /b /wait /low "%ProgramFiles%\Blender Foundation\Blender 5.3\blender.exe" -b -t 8 --factory-startup -P tools\%SCRIPT%.py -- obj\rocketbox obj\kombover > obj\shoot.log 2>&1
findstr /c:"Error" /c:"line " obj\shoot.log
echo SHOOT DONE
exit /b 0
:unlock
rem a running copy keeps its exe locked, but Windows still lets it be renamed
if not exist "%~1" exit /b 0
del /q "%~1" >nul 2>nul
if exist "%~1" move /y "%~1" "obj\%~n1.running%RANDOM%.exe" >nul 2>nul
exit /b 0
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
if not exist doorways97.exe (echo BUILD FAILED: no doorways97.exe & exit /b 1)
rem Developer self test: only when obj\autotest exists (obj\ is never committed). No window, no sound; pictures and a log go to test_results\.
if not exist obj\autotest goto ship
rem The test of the achievements needs somebody to talk to: a stand-in for Steam's DLL. It stays in obj\.
where cl >nul 2>nul && findstr /c:"achieve" /c:"all" obj\autotest >nul && (
  if not exist obj\fakesteam mkdir obj\fakesteam
  cl /nologo /std:c++17 /O1 /EHsc /MT /LD /Foobj\fakesteam\ /Feobj\fakesteam\steam_api64.dll tools\fakesteam.cpp || (echo BUILD FAILED: tools\fakesteam.cpp & exit /b 1)
)
rem With the word valid in it, the Vulkan SDK's validation layer watches every call and writes to test_results\validation.log
if exist test_results\validation.log del /q test_results\validation.log
findstr /c:"valid" obj\autotest >nul && for /d %%d in ("C:\VulkanSDK\*") do (
  set "VK_LAYER_PATH=%%d\Bin"
  set "VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation"
  set "VK_LAYER_VALIDATE_SYNC=1"
  set "VK_LAYER_DEBUG_ACTION=VK_DBG_LAYER_ACTION_LOG_MSG"
  set "VK_LAYER_REPORT_FLAGS=error,warn,perf,info"
  set "VK_LAYER_LOG_FILENAME=test_results\validation.log"
)
start "" /wait /low doorways97.exe --test
rem a crash has a negative number, so "if errorlevel 1" would miss it
if not "%errorlevel%"=="0" echo THE SELF TEST REPORTED A FAILURE
if exist test_results\test.log type test_results\test.log
if exist test_results\validation.log (echo VALIDATION: & type test_results\validation.log)
:ship
call :unlock doorways97_prebuilt.exe
copy /y doorways97.exe doorways97_prebuilt.exe >nul || (echo BUILD FAILED: could not copy doorways97_prebuilt.exe & exit /b 1)
rem The game used to be called netnav. The launcher would list an old prebuilt exe as a second game, so it goes away.
for %%f in (netnav.exe netnav_prebuilt.exe) do call :unlock %%f
for %%s in (doorways97_prebuilt.exe) do echo PREBUILT SIZE %%~zs bytes
echo BUILD OK
exit /b 0
