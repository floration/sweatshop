@echo off
rem Builds huntergather.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
rem Developer extras, both need Blender 5.3 and are not needed for a normal build:
rem   export.req   rebuilds data\pack.bin (models, island, pictures). Holds "all", or "keep" to keep the pictures,
rem                or "kinds" to only take pictures of the families of finds.
rem   styles.req   renders the art style pictures into styles\. Holds "draft" or "final", then what to render.
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj
if not exist vkheaders xcopy /e /i /q ..\remi-gaillard\vkheaders vkheaders >nul
set "BL=C:\Program Files\Blender Foundation\Blender 5.3\blender.exe"
if exist styles.req goto styles
if exist export.req goto export
goto shaders
:styles
if not exist "%BL%" (echo BUILD FAILED: Blender not found & exit /b 1)
set /p ARGS=<styles.req
del styles.req
set "PY=styles"
echo %ARGS% | findstr /i "2A 2B 2C 2D 2E" >nul && set "PY=variants"
echo %ARGS% | findstr /i "2F" >nul && set "PY=wii"
echo %ARGS% | findstr /i "2G" >nul && set "PY=marionette"
echo %ARGS% | findstr /i "fish" >nul && set "PY=fishing"
rem lowest priority and 10 of the 20 threads, people use this PC
start "" /b /wait /low /affinity 3FF "%BL%" -b --python-exit-code 1 -P tools\%PY%.py -- %ARGS% > obj\styles.log 2>&1
if errorlevel 1 (
  findstr /v /c:"Fra:" obj\styles.log
  echo BUILD FAILED: styles
  exit /b 1
)
findstr /c:"STYLE" /c:"flock" /c:"Warning" obj\styles.log
echo BUILD OK
exit /b 0
:export
if not exist "%BL%" (echo BUILD FAILED: Blender not found & exit /b 1)
set /p ARGS=<export.req
del export.req
start "" /b /wait /low /affinity 3FF "%BL%" -b --python-exit-code 1 -P tools\export.py -- %ARGS% > obj\export.log 2>&1
if errorlevel 1 (
  findstr /v /c:"Fra:" obj\export.log
  echo BUILD FAILED: export
  exit /b 1
)
findstr /c:"PACK" obj\export.log
if not exist src\main.cpp exit /b 0
:shaders
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -Ishaders -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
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
echo Building with Visual C++
call :unlock huntergather.exe
rc /nologo /fo obj\assets.res src\assets.rc || (echo BUILD FAILED: resources & exit /b 1)
if exist film.req goto film
if exist concept.req goto concept
rem /Os /Gw: small code, the exe has to stay below 20 MB
cl /nologo /std:c++17 /O2 /Os /Gw /GR- /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Fehuntergather.exe src\main.cpp obj\assets.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib ole32.lib windowscodecs.lib
goto done
:concept
rem Draws the plan of something that is not in the game yet, src\concept.h, into test_results\swamp_concept. The game's exe stays as it is.
del concept.req
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /wd4505 /DCONCEPT /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\concept.obj /Fehuntergather_concept.exe src\main.cpp obj\assets.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib ole32.lib windowscodecs.lib
if errorlevel 1 (echo BUILD FAILED: concept & exit /b 1)
start "" /wait /belownormal huntergather_concept.exe --test
del huntergather_concept.exe
type test_results\log.txt
echo CONCEPT BUILD OK
exit /b 0
rem Films the desert, src\film.h, into test_results\desert.mp4. The game's exe stays as it is.
:film
del film.req
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /wd4505 /DCONCEPT /DFILM /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\film.obj /Fehuntergather_film.exe src\main.cpp obj\assets.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib ole32.lib windowscodecs.lib mfuuid.lib
if errorlevel 1 (echo BUILD FAILED: film & exit /b 1)
if not exist test_results mkdir test_results
start "" /wait /belownormal huntergather_film.exe --test
del huntergather_film.exe
type test_results\log.txt
echo FILM BUILD OK
exit /b 0
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
call :unlock huntergather.exe
windres src\assets.rc -o obj\assets.o || (echo BUILD FAILED: resources & exit /b 1)
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o huntergather.exe src/main.cpp obj/assets.o -lwinmm -lgdi32 -luser32 -lole32 -lwindowscodecs
goto done
:unlock
rem A running game keeps its exe locked, but Windows still lets it be renamed: move it into obj\ so the build can write a new one.
if not exist "%~1" exit /b 0
2>nul (>>"%~1" call ) && exit /b 0
set /a "N=%RANDOM%"
move /y "%~1" "obj\%~n1.running%N%.exe" >nul 2>nul
exit /b 0
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
call :unlock huntergather_prebuilt.exe
copy /y huntergather.exe huntergather_prebuilt.exe >nul || (echo BUILD FAILED: could not copy huntergather_prebuilt.exe & exit /b 1)
for %%f in (huntergather_prebuilt.exe) do echo PREBUILT SIZE %%~zf
rem Developer self-test: only when obj\autotest exists (obj\ is never committed). Plays through the rules, then saves pictures in test_results\.
if exist obj\autotest (
  if not exist test_results mkdir test_results
  rem A full run is about 3 GB of pictures, so only the latest run is kept.
  if exist test_results\latest rmdir /s /q test_results\latest
  mkdir test_results\latest
  start "" /wait /belownormal huntergather.exe --test
  type test_results\log.txt
)
echo BUILD OK
exit /b 0
