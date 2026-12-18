@echo off
rem Builds duel.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem The vendored Vulkan headers come from a sibling project the first time (they are committed afterwards).
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
rem The text font (goochie's uploads\GLAMOROUS.otf) is baked into the exe as the byte list src\font_glamorous.inc
if not exist assets mkdir assets
if not exist assets\glamorous.otf if exist uploads\GLAMOROUS.otf copy /y uploads\GLAMOROUS.otf assets\glamorous.otf >nul
if exist assets\glamorous.otf if not exist src\font_glamorous.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\glamorous.otf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_glamorous.inc', $s.ToString())"
if not exist src\font_glamorous.inc echo 0, > src\font_glamorous.inc
rem (older fonts, no longer built in)
for %%x in (pggene dalmation goma commando vasca aerobus geometrica newdropera megalomania megalomania_hollow) do if exist src\font_%%x.inc del /q src\font_%%x.inc
for %%x in (goma_octagon.ttf dalmation.otf pggene.ttf) do if exist assets\%%x del /q assets\%%x
rem The character came as a split zip (uploads\Idle.zip.001-003) holding a Mixamo FBX. It is unpacked into obj\idle
rem (not committed); tools\export_model.py, run in Blender, turned it into the committed assets\heraklios.mdl/.jpg:
rem   blender -b -P tools\export_model.py -- obj\idle\Idle.fbx assets\heraklios 1024 single
if not exist obj mkdir obj
if exist assets\idle rmdir /s /q assets\idle
if exist uploads\Idle.zip.003 if not exist obj\idle\ (
  copy /b uploads\Idle.zip.001+uploads\Idle.zip.002+uploads\Idle.zip.003 obj\idle.zip >nul
  powershell -NoProfile -Command "Expand-Archive -Force 'obj\idle.zip' 'obj\idle'"
)
rem Heraklios is re-exported (into obj\, then copied over on success) whenever assets\heraklios.log doesn't say
rem "exporter v4": v4 adds the bone skeleton (names, parents, joint positions) the ragdoll is built from.
set "BLENDER=C:\Program Files\Blender Foundation\Blender 5.3\blender.exe"
findstr /c:"exporter v4" assets\heraklios.log >nul 2>&1
if errorlevel 1 if exist "%BLENDER%" if exist obj\idle\Idle.fbx (
  echo Re-exporting Heraklios with its skeleton in Blender
  if exist obj\heraklios_new.mdl del /q obj\heraklios_new.mdl
  "%BLENDER%" -b -P tools\export_model.py -- obj\idle\Idle.fbx obj\heraklios_new 1024 single run_f=uploads\Run_Forward.fbx run_b=uploads\Run_Backward.fbx run_l=uploads\Run_Left.fbx run_r=uploads\Run_Right.fbx !jump=uploads\Jump.fbx !death=uploads\Death.fbx >obj\blender_heraklios.log 2>&1
  if exist obj\heraklios_new.log (
    copy /y obj\heraklios_new.mdl assets\heraklios.mdl >nul
    copy /y obj\heraklios_new.jpg assets\heraklios.jpg >nul
    copy /y obj\heraklios_new.log assets\heraklios.log >nul
  ) else (echo Blender export failed, see obj\blender_heraklios.log)
)
if not exist assets\heraklios.mdl (echo BUILD FAILED: assets\heraklios.mdl missing & exit /b 1)
rem The player model is Heraklios (goochie went back to it from the UE5 skeleton test, uploads\duel_skel.fbx;
rem tools\export_ue5.py and assets\duel_skel.* are kept but not built in)
> src\model_res.rc echo 101 RCDATA "assets\\heraklios.mdl"
>> src\model_res.rc echo 102 RCDATA "assets\\heraklios.jpg"
rem The map is goochie's uploads\acidwdm2_converted.map, copied to assets\acidwdm2.map and baked in as text; the game
rem builds its brushes, concrete mesh and lighting at startup. (The old Aerowalk conversion, tools\export_map.py and
rem assets\aerowalk.*, is no longer built in.)
if exist uploads\acidwdm2_converted.map copy /y uploads\acidwdm2_converted.map assets\acidwdm2.map >nul
if not exist assets\acidwdm2.map (echo BUILD FAILED: assets\acidwdm2.map missing & exit /b 1)
rem Player matcaps: red on enemies (uploads\image.png, copied once), orange on friendlies. The orange one arrived
rem under the same name and was overwritten, so it is picked up from uploads\matcap_orange.png or uploads\orange.png
rem when re-sent; until then src\matcap_orange.rc stays empty and the game recolours the red one to orange.
if not exist assets\matcap_red.png if exist uploads\image.png copy /y uploads\image.png assets\matcap_red.png >nul
if not exist assets\matcap_orange.png if exist uploads\matcap_orange.png copy /y uploads\matcap_orange.png assets\matcap_orange.png >nul
if not exist assets\matcap_orange.png if exist uploads\orange.png copy /y uploads\orange.png assets\matcap_orange.png >nul
if exist assets\matcap_orange.png (echo 105 RCDATA "assets\\matcap_orange.png"> src\matcap_orange.rc) else (type nul > src\matcap_orange.rc)
if not exist assets\matcap_red.png (echo BUILD FAILED: assets\matcap_red.png missing & exit /b 1)
rem The enemy matcap is the shiny green one again (assets\matcap_green.png, restored from git history).
rem Blood: goochie's red ink stain sheet, cut into separate splats at startup (model.h buildBloodAtlas)
if exist uploads\red-ink-stains_1017-9219.png copy /y uploads\red-ink-stains_1017-9219.png assets\blood_stains.png >nul
if not exist assets\blood_stains.png (echo BUILD FAILED: assets\blood_stains.png missing & exit /b 1)
if not exist assets\matcap_green.png (echo BUILD FAILED: assets\matcap_green.png missing & exit /b 1)
rem (the three Warfork JH maps are no longer baked in: goochie, to keep the exe under 8 MB)
rem The F4 skeleton panel's human skeleton: goochie's uploads\skeleton_mixamo_model.glb, baked in as is (skel.h reads it)
if exist uploads\skeleton_mixamo_model.glb copy /y uploads\skeleton_mixamo_model.glb assets\skeleton.glb >nul
if not exist assets\skeleton.glb (echo BUILD FAILED: assets\skeleton.glb missing & exit /b 1)
if exist assets\matcap_purple.png del /q assets\matcap_purple.png
rem (the world matcaps were dropped for the z-buffer view; the old PNGs are no longer built in)
if exist assets\matcap_world.png del /q assets\matcap_world.png
if exist assets\matcap_world2.png del /q assets\matcap_world2.png
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -Ishaders -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
:compiler
if not exist src\spv\world.frag.inc (echo BUILD FAILED: no glslc and no committed src\spv & exit /b 1)
if not exist src\spv\post.frag.inc (echo BUILD FAILED: no glslc and no committed src\spv\post.frag.inc & exit /b 1)
rem A running game locks its exe; Windows still lets a running exe be renamed, so move locked ones aside.
del /q duel_old*.exe >nul 2>nul
if exist duel.exe del /q duel.exe >nul 2>nul
if exist duel.exe ren duel.exe duel_old%RANDOM%.exe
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
rc /nologo /fo obj\duel.res src\duel.rc || goto rcfail
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Feduel.exe src\main.cpp obj\duel.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib ws2_32.lib ole32.lib windowscodecs.lib mfplat.lib mfreadwrite.lib mfuuid.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
windres src/duel.rc -O coff -o obj/duel_res.o || goto rcfail
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o duel.exe src/main.cpp obj/duel_res.o -lws2_32 -lwinmm -lgdi32 -luser32 -lole32 -lwindowscodecs -lmfplat -lmfreadwrite -lmfuuid
goto done
:rcfail
echo BUILD FAILED: could not compile the resources
exit /b 1
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
if exist duel_prebuilt.exe del /q duel_prebuilt.exe >nul 2>nul
if exist duel_prebuilt.exe ren duel_prebuilt.exe duel_oldpre%RANDOM%.exe
copy /y duel.exe duel_prebuilt.exe >nul || (echo BUILD FAILED: could not copy duel_prebuilt.exe & exit /b 1)
rem Headless check of the map collision, movement and bot routes (no window); the report is printed, not fatal.
if exist obj\selftest.txt del /q obj\selftest.txt
start "" /wait duel.exe -selftest obj\selftest.txt
if exist obj\selftest.txt (type obj\selftest.txt) else (echo selftest did not run)
rem Screenshots: a hidden window renders two frames (third and first person) to shots\duel_*.png; not fatal.
if not exist shots mkdir shots
del /q shots\duel_third.png shots\duel_first.png shots\duel_textured.png shots\duel_graded.png >nul 2>nul
start "" /wait duel.exe -shot shots\duel
if exist shots\duel_third.png (echo screenshots saved to shots\) else (echo screenshots were not saved)
for %%A in (duel_prebuilt.exe) do echo PREBUILT SIZE %%~zA bytes
if exist shots\duel_zap.gif del /q shots\duel_zap.gif
if exist shots\duel_zap.mp4 for %%A in (shots\duel_zap.mp4) do echo MP4 SIZE %%~zA bytes
echo BUILD OK
exit /b 0
