@echo off
rem Builds gato.exe with whatever C++ compiler this PC has: Visual Studio or its Build Tools first, then g++.
rem With the Vulkan SDK installed the shaders are recompiled into src\spv first; otherwise the committed ones are used.
rem Developer extras: a file cat.req rebuilds data\cat.bin with Blender, a file shots.req (words: town cat coats gait acts poses curl jump tree behind trans ui all) renders pictures into shots\.
setlocal
cd /d "%~dp0"
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
if not exist src\font_determination.inc if exist ..\ggmap\src\font_determination.inc copy /y ..\ggmap\src\font_determination.inc src\ >nul
if not exist obj mkdir obj
if not exist src\spv mkdir src\spv
set "BL=C:\Program Files\Blender Foundation\Blender 5.3\blender.exe"
if not exist probe.req goto noprobe
del probe.req
start "" /b /wait /low /affinity 3FF "%BL%" -b -P tools\probe.py > obj\probe.log 2>&1
:noprobe
if not exist cat.req goto shaders
if not exist "%BL%" (echo BUILD FAILED: Blender not found & exit /b 1)
del cat.req
start "" /b /wait /low /affinity 3FF "%BL%" -b --python-exit-code 1 -P tools\cat.py -- all > obj\cat.log 2>&1
if errorlevel 1 (type obj\cat.log & echo BUILD FAILED: the cat model & exit /b 1)
findstr /b "INFO" obj\cat.log
:shaders
if not exist ref.req goto noref
del ref.req
ffprobe -v error -show_entries stream=width,height,r_frame_rate,nb_frames,duration -of csv "uploads\cat_run_behind_view.mp4"
start "" /b /wait /low ffmpeg -y -v error -i "uploads\cat_run_behind_view.mp4" -vf "fps=2,scale=320:-2,tile=6x5" -frames:v 1 obj\ref_all.png
start "" /b /wait /low ffmpeg -y -v error -i "uploads\cat_run_behind_view.mp4" -vf "scale=400:-2,tile=6x4" -frames:v 6 obj\ref_%%02d.png
:noref
rem vid.req: lines "name fps url", real cat clips to look at. They land in obj\vid_<name>\ with contact sheets next to them.
if not exist vid.req goto novid
rem More words after the url: from which second on, and which part of the picture (width:height:x:y), to look closer at a clip that is already there: sheets z01.jpg...
for /f "usebackq tokens=1,2,3,4,5" %%a in ("vid.req") do (
  if not exist "obj\vid_%%a" mkdir "obj\vid_%%a"
  if not exist "obj\vid_%%a\clip.mp4" curl -sS -f -L --retry 4 --retry-delay 25 --max-time 300 -A "Mozilla/5.0" -o "obj\vid_%%a\clip.mp4" "%%c"
  if exist "obj\vid_%%a\clip.mp4" ffprobe -v error -show_entries format=duration,size -of csv "obj\vid_%%a\clip.mp4"
  if "%%e"=="" if exist "obj\vid_%%a\clip.mp4" start "" /b /wait /low ffmpeg -y -v error -threads 6 -i "obj\vid_%%a\clip.mp4" -vf "fps=%%b,scale=320:-2,tile=5x5" -frames:v 6 "obj\vid_%%a\s%%02d.jpg"
  if not "%%e"=="" start "" /b /wait /low ffmpeg -y -v error -threads 6 -ss %%d -i "obj\vid_%%a\clip.mp4" -vf "fps=%%b,crop=%%e,scale=400:-2,tile=4x6" -frames:v 2 "obj\vid_%%a\z%%02d.jpg"
)
del vid.req
if exist vidonly.req (del vidonly.req & echo clips only, nothing was built & exit /b 1)
:novid
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
:compiler
set "CC="
where cl >nul 2>nul && set "CC=msvc"
if defined CC goto build
set "VSI=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
if not exist "%VSI%\vswhere.exe" goto gcc
set "VS="
for /f "usebackq delims=" %%i in (`"%VSI%\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS goto gcc
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
where cl >nul 2>nul && set "CC=msvc"
if defined CC goto build
:gcc
where g++ >nul 2>nul || goto none
set "CC=gcc"
:build
echo Compiling %time%
if "%CC%"=="gcc" (
  windres -i src/app.rc -o obj/app.o || goto failed
  g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o gato.exe src/main.cpp obj/app.o -lwinmm -lgdi32 -luser32 || goto failed
) else (
  rc /nologo /i . /fo obj\app.res src\app.rc || goto failed
  cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Fegato.exe src\main.cpp obj\app.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib || goto failed
)
echo Testing %time%
start "" /low /wait gato.exe --selftest
set "BAD=%errorlevel%"
type obj\selftest.log
if not exist shots.req goto tested
set /p SARGS=<shots.req
start "" /low /wait gato.exe --shots %SARGS%
type obj\shots.log
del shots.req
:tested
echo Tested %time%
if not "%BAD%"=="0" (echo BUILD FAILED: a test did not pass & exit /b 1)
copy /y gato.exe gato_prebuilt.exe >nul || (echo BUILD FAILED: could not copy gato_prebuilt.exe & exit /b 1)
echo BUILD OK
exit /b 0
:failed
echo BUILD FAILED
exit /b 1
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
