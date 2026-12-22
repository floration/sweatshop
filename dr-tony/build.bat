@echo off
rem Builds drtony.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
rem Developer jobs: put words in obj\do and they run with the build. Tools: levels audio songs art. Self tests: flow map window all0-all3 sheet0-sheet10.
setlocal enabledelayedexpansion
cd /d "%~dp0"
if not exist obj mkdir obj
set "JOBS="
set "LAB="
if exist obj\do set /p JOBS=<obj\do
if exist obj\lab set /p LAB=<obj\lab
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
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
set "CL_=cl /nologo /std:c++17 /O2 /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /wd4554 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Isrc /Foobj\"
for %%j in (%JOBS%) do (
  if "%%j"=="levels" (%CL_% /Feobj\lab.exe tools\lab.cpp || goto fail) & obj\lab.exe %LAB%
  if "%%j"=="audio" (%CL_% /Feobj\bake_audio.exe tools\bake_audio.cpp || goto fail) & (obj\bake_audio.exe || goto fail)
  if "%%j"=="songs" (%CL_% /Feobj\songlab.exe tools\songlab.cpp || goto fail) & (obj\songlab.exe || goto fail)
  if "%%j"=="art" (%CL_% /Feobj\artlab.exe tools\artlab.cpp || goto fail) & (obj\artlab.exe || goto fail)
  if "%%j"=="toolsonly" exit /b 0
)
echo Building with Visual C++
%CL_% /MT /Fedrtony.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib || goto fail
goto done
:gcc
where g++ >nul 2>nul || (echo BUILD FAILED: no C++ compiler found. Install Visual Studio Build Tools or MinGW-w64 & exit /b 1)
echo Building with g++
g++ -std=c++17 -O2 -w -static -mwindows -Ivkheaders -Isrc -o drtony.exe src\main.cpp -luser32 -lgdi32 -lwinmm || goto fail
:done
copy /y drtony.exe drtony_prebuilt.exe >nul || goto fail
rem self tests run side by side, then their logs are shown
set "TESTS="
for %%j in (%JOBS%) do if not "%%j"=="levels" if not "%%j"=="audio" if not "%%j"=="songs" if not "%%j"=="art" set "TESTS=!TESTS! %%j"
if defined TESTS (
  for %%j in (!TESTS!) do if exist test_results\log_%%j.txt del test_results\log_%%j.txt
  for %%j in (!TESTS!) do start "" drtony.exe --test %%j
  for /l %%n in (1,1,110) do (
    set "LEFT="
    for %%j in (!TESTS!) do findstr /b /c:"done" /c:"FAIL CRASH" test_results\log_%%j.txt >nul 2>nul || set "LEFT=1"
    if defined LEFT ping -n 2 127.0.0.1 >nul
  )
  for %%j in (!TESTS!) do type test_results\log_%%j.txt
)
for %%f in (drtony_prebuilt.exe test_results\map_all.png test_results\sheet*.png) do if exist "%%f" echo SIZE %%~nxf %%~zf
echo BUILD OK
exit /b 0
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:fail
echo BUILD FAILED
exit /b 1
