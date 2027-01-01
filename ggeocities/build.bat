@echo off
rem Builds ggeocities.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
setlocal
cd /d "%~dp0"
if not exist assets\fonts mkdir assets\fonts
if not exist obj mkdir obj
rem Lettering comes from the 260 original fonts in ..\fonts. Copies are kept here so this folder builds on its own.
set "FONTS=Hardpoint Runecarver Elderglyph Grimoire ArcaneSigil Cryptwick Dragonscale Starlane Ionframe Stitchface Bloodletter Voidrunner Nightcrawl NebulaSoft QuasarGrid Clawmark Telemetry ExoPanel Glitchmarket Synthskin Megacorp Chromejack BlackIce ApexLine BouncyCastle Tangram Toybox Jellybean Gumdrop NitroBurst InsertCoin HiScore GameOver SaloonDoor CommonGround WantedPoster VelvetRope Postmark SodaFountain CastIron NeonDiner FreshPaint Marshmallow Dumpling Chrysanthemum JazzCellar Skyscraper RevolvingDoor TightSqueeze MidnightRevue Heartstrings TallBit NameTile FlatBit PotatoStamp CutPaper TornPaper HighNoon DearFriend CrossStitch Thornbush VarsityBlock Lollipop KowloonRain Blueprint PokerChip GrandLobby Kingsmark"
set "FONTS=%FONTS% IvoryTower FastSignature HyperionDeck Phosphor FlightDeck JewelBox WeddingCake Farmstead LeafLeap WarmMilk Junglevine VenetianBlind RingBinder Blockwise Dancefloor IronFist ShoryuInk DojoSign Ruinstone GardenGate ChampagneToast SilkThread Elvensong Northbound OpenWindow SlowSunday BubbleWrap GlassElevator Trailmark Flagpole Toolbox Warroom LaceTrim RecipeBox LoveLetter OldOrchard SchoolDesk Cityplanner Clueless Mindmaze Lightbulb CarbonCopy MorgueTag LoadingDock IndexCard TheaterRow SkyWriter Beanpole Cabinet Manaflow MarqueeBulb GoldRush NeonVein GrooveMachine Dwarfhold BrandingIron SynthPop Tidepool Noodle RubberDuck"
set "FONTS=%FONTS% Bookshelf Gunmetal HollowAsylum StaticGhost Slipstream Holotag Dyson SoapBubble Equalizer Blastwave Netrunner Datastream Rampage PipeDream Tycoon Spreadsheet Starbit LastBreath MiddleName HollowBit LeaningBit BlobGrid Cloudhop RedlineRush TurboGrid Podium Skyship Citadel OceanLiner Versus Uppercut Scoreboard Grandstand JerseyNumber VinylSpin AttractMode BonusStage Joystick VectorRider BloodsportArena ComboBreaker Bassline StationClock Kickflare Ansible Strikeforce"
for %%f in (%FONTS%) do if not exist "assets\fonts\%%f.ttf" for /d %%d in (..\fonts\ttf\*) do if exist "%%d\%%f-Bold.ttf" copy /y "%%d\%%f-Bold.ttf" "assets\fonts\%%f.ttf" >nul
rem Handwriting from the open collection of github.com/google/fonts, unchanged; the licenses are in assets\fonts\licenses
set "HANDS=ReenieBeanie NothingYouCouldDo GiveYouGlory OverTheRainbow AnnieTelescope GirlNextDoor ShadowsIntoLight SwankyMooMoo WaitingSunrise LaBelleAurore GloriaHallelujah SueEllen Zeyada NewDay Cedarville JustMeAgain IndieFlower CoveredGrace PermanentMarker RockSalt GochiHand ArchitectsDaughter DeliciousHand SchoolBell ComingSoon CraftyGirls HomemadeApple SedgwickAve SedgwickDisplay FingerPaint Kristi CabinSketch WalterTurncoat"
if not exist assets\fonts\Determination.ttf copy /y ..\ggtexture\assets\determination.ttf assets\fonts\Determination.ttf >nul
rem Newsprint alone weighed 640 KB, so it was dropped
if exist assets\fonts\Newsprint.ttf del /q assets\fonts\Newsprint.ttf
break > obj\fonts.rc
for %%f in (%FONTS% %HANDS% Determination) do echo %%f RCDATA "obj/fonts/%%f.z">> obj\fonts.rc
for %%f in (%FONTS% %HANDS% Determination) do if not exist "assets\fonts\%%f.ttf" echo MISSING FONT %%f
rem The ASCII tab has the FIGlet fonts of github.com/patorjk/figlet.js, credits and all. Five of them say they may not be passed on, so those stay out.
if not exist assets\figlet if exist ascii_src\figletjs\fonts (mkdir assets\figlet & copy /y ascii_src\figletjs\fonts\*.flf assets\figlet\ >nul & copy /y ascii_src\figletjs\LICENSE.txt assets\figlet\LICENSE.txt >nul)
for %%f in (Nipples Tombstone "Santa Clara" 3x5 Letters) do if exist "assets\figlet\%%~f.flf" del /q "assets\figlet\%%~f.flf"
if exist assets\figlet\LICENSE.txt if exist ascii_src rmdir /s /q ascii_src
echo FIGLET RCDATA "obj/fonts/FIGLET.z">> obj\fonts.rc
rem The Shaders tab grew out of ..\ggshaders. Its files are copied here once and have a life of their own since then.
for %%d in (src\ggs src\ggs\spv shaders shaders\lib shaders\imported nodes vkheaders) do if not exist %%d mkdir %%d
for %%f in (base glsl lib gen font_trace preset files export render ui app ggfx) do if not exist src\ggs\%%f.h if exist ..\ggshaders\src\%%f.h copy /y ..\ggshaders\src\%%f.h src\ggs\%%f.h >nul
for %%f in (ui.vert ui.frag full.vert stage.frag example.glsl) do if not exist shaders\%%f if exist ..\ggshaders\shaders\%%f copy /y ..\ggshaders\shaders\%%f shaders\%%f >nul
for %%f in (core effects screen materials stuff grounds skies lab) do if not exist shaders\lib\%%f.glsl if exist ..\ggshaders\shaders\lib\%%f.glsl copy /y ..\ggshaders\shaders\lib\%%f.glsl shaders\lib\%%f.glsl >nul
for %%f in (looks fx_text paints) do if not exist shaders\imported\%%f.glsl if exist ..\ggshaders\shaders\imported\%%f.glsl copy /y ..\ggshaders\shaders\imported\%%f.glsl shaders\imported\%%f.glsl >nul
for %%f in (NODES effects) do if not exist nodes\%%f.txt if exist ..\ggshaders\nodes\%%f.txt copy /y ..\ggshaders\nodes\%%f.txt nodes\%%f.txt >nul
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
set RID=99
for %%f in (shaders/lib/core.glsl shaders/lib/effects.glsl shaders/lib/screen.glsl shaders/lib/materials.glsl shaders/lib/stuff.glsl shaders/lib/grounds.glsl shaders/lib/skies.glsl shaders/lib/lab.glsl shaders/imported/looks.glsl shaders/imported/fx_text.glsl shaders/imported/paints.glsl) do call :rcline "%%f"
set RID=199
for %%f in (nodes/NODES.txt nodes/effects.txt src/ggs/ggfx.h shaders/example.glsl) do call :rcline "%%f"
rem The fixed shaders of that tab are only compiled when the Vulkan SDK is there; otherwise the committed ones are used
set "SDK="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "SDK=%VULKAN_SDK%\Bin"
if not defined SDK for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "SDK=%%d\Bin"
if not defined SDK goto compiler
set "BAD="
for %%f in (shaders\*.vert shaders\*.frag) do "%SDK%\glslc.exe" --target-env=vulkan1.3 -mfmt=c -o "src\ggs\spv\%%~nxf.inc" "%%f" || set BAD=1
if defined BAD (echo BUILD FAILED: a shader did not compile & exit /b 1)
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
call :unlock ggeocities.exe
rem the fonts are squeezed first, or the exe would be too big to send around
cl /nologo /O1 /MT /EHsc /D_CRT_SECURE_NO_WARNINGS /Foobj\pack.obj /Feobj\pack.exe src\pack.cpp || goto done
obj\pack.exe || goto done
rc /nologo /i . /fo obj\fonts.res obj\fonts.rc || goto done
cl /nologo /std:c++17 /O2 /Ob1 /Gw /fp:fast /MT /EHsc /W3 /utf-8 /bigobj /wd4018 /wd4244 /wd4305 /wd4267 /wd4838 /wd4996 /D_CRT_SECURE_NO_WARNINGS /D_WIN32_WINNT=0x0A00 /DNOMINMAX /Isrc /Ivkheaders /MP2 /Foobj\ /Feggeocities.exe src\main.cpp src\shadertab.cpp obj\fonts.res /link /MAP:obj\ggeocities.map /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib winmm.lib advapi32.lib ole32.lib comdlg32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
call :unlock ggeocities.exe
g++ -O1 -static -o obj\pack.exe src/pack.cpp || goto done
obj\pack.exe || goto done
windres -I . obj\fonts.rc -O coff -o obj\fonts.res || goto done
g++ -std=c++17 -O2 -static -mwindows -Wa,-mbig-obj -D_WIN32_WINNT=0x0A00 -DNOMINMAX -Isrc -Ivkheaders -o ggeocities.exe src/main.cpp src/shadertab.cpp obj\fonts.res -lgdi32 -luser32 -lshell32 -lwinmm -ladvapi32 -lole32 -lcomdlg32 -luuid -lwindowscodecs
goto done
:rcline
set /a RID+=1
echo %RID% RCDATA "%~1">> obj\fonts.rc
exit /b 0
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
if not "%errorlevel%"=="0" echo THE SELF TEST REPORTED A FAILURE OR STOPPED HALFWAY
type test_results\test.log
:ship
call :unlock ggeocities_prebuilt.exe
copy /y ggeocities.exe ggeocities_prebuilt.exe >nul || (echo BUILD FAILED: could not copy ggeocities_prebuilt.exe & exit /b 1)
for %%s in (ggeocities_prebuilt.exe) do echo PREBUILT SIZE %%~zs bytes
echo BUILD OK
exit /b 0
