@echo off
rem Builds remi-gaillard.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
for %%f in (shaders\*.vert shaders\*.frag shaders\*.comp) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -Ishaders -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
:compiler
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
call :unlock remi-gaillard.exe
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Feremi-gaillard.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib ole32.lib mfuuid.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
call :unlock remi-gaillard.exe
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o remi-gaillard.exe src/main.cpp -lwinmm -lgdi32 -luser32 -lole32 -lmfuuid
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
call :unlock remi-gaillard_prebuilt.exe
copy /y remi-gaillard.exe remi-gaillard_prebuilt.exe >nul || (echo BUILD FAILED: could not copy remi-gaillard_prebuilt.exe & exit /b 1)
rem Developer self-test: only when obj\autotest exists (obj\ is never committed). Checks the physics and the dribbling, then
rem saves pictures in test_results\. With the word physics in that file, only the checks, without a window;
rem with the word guy, only the man with the book; with the word steps, only how the boots step;
rem with the word career, only the menus and the career, test_results\c_*.png;
rem with the word levels, only the favela court and the big pitch, test_results\l_*.png;
rem with the word film, no checks but a video of shots at him, test_results\shooting_him.mp4;
rem with the word goals, a video of all kinds of strikes at goal, test_results\goals.mp4.
rem with the word swings, one of the boots in ten kinds of strikes, test_results\swings.mp4, and sheets of pictures of each.
rem with the word dribbles, the boots dribbling, test_results\dribbling.mp4 and sheets of pictures.
rem The word sheet draws art\strike_sheet.png instead, the animation sheet of a strike (tools\sheet.cpp, needs Visual C++).
if exist obj\autotest findstr /c:"sheet" obj\autotest >nul && (
  cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /wd4505 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Feobj\sheet.exe tools\sheet.cpp || (echo BUILD FAILED: sheet & exit /b 1)
  start "" /b /wait /belownormal obj\sheet.exe || (echo BUILD FAILED: sheet did not run & exit /b 1)
  for %%s in (art\*.png) do echo %%~nxs: %%~zs bytes
  echo BUILD OK
  exit /b 0
)
if exist obj\autotest (
  if not exist test_results mkdir test_results
  set "PART="
  findstr /c:"physics" obj\autotest >nul && set "PART=--physics"
  findstr /c:"guy" obj\autotest >nul && set "PART=--guy"
  findstr /c:"steps" obj\autotest >nul && set "PART=--steps"
  findstr /c:"career" obj\autotest >nul && set "PART=--career"
  findstr /c:"levels" obj\autotest >nul && set "PART=--levels"
  findstr /c:"film" obj\autotest >nul && set "PART=--film"
  findstr /c:"goals" obj\autotest >nul && set "PART=--film-goals"
  findstr /c:"topbin" obj\autotest >nul && set "PART=--film-topbin"
  findstr /c:"dribbles" obj\autotest >nul && set "PART=--film-dribbles"
  findstr /c:"swings" obj\autotest >nul && set "PART=--film-swings"
  findstr /c:"swings back" obj\autotest >nul && set "PART=--film-swings-back"
  call start "" /wait /belownormal remi-gaillard.exe --test %%PART%%
  type test_results\log.txt
  for %%s in (test_results\*.mp4) do echo %%~nxs: %%~zs bytes
)
echo BUILD OK
exit /b 0
