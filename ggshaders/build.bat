@echo off
rem Builds ggshaders.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the program's own fixed shaders are recompiled into src\spv; otherwise the committed ones are used.
rem The node library is not compiled here: the program does that itself, while it runs.
setlocal EnableDelayedExpansion
cd /d "%~dp0"
rem With the self-test on, everything runs at the lowest priority on 10 threads at most, so the PC stays usable meanwhile
if exist obj\autotest if not defined GG_EASY (
  set GG_EASY=1
  start "" /b /wait /low /affinity 3FF cmd /c .\build.bat
  goto :eof
)
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
rem Effects of other projects that the library turns into nodes; copies of them are kept in here
if not exist shaders\imported mkdir shaders\imported
if not exist shaders\imported\looks.glsl if exist ..\ggtext\src\looks.glsl copy /y ..\ggtext\src\looks.glsl shaders\imported\looks.glsl >nul
if not exist shaders\imported\fx_text.glsl if exist ..\ggtext\src\imported\fx_text.glsl copy /y ..\ggtext\src\imported\fx_text.glsl shaders\imported\fx_text.glsl >nul
if not exist shaders\imported\paints.glsl if exist ..\ggpaint\shaders\fx.glsl copy /y ..\ggpaint\shaders\fx.glsl shaders\imported\paints.glsl >nul
for %%f in (looks fx_text paints) do if not exist shaders\imported\%%f.glsl (echo BUILD FAILED: shaders\imported\%%f.glsl missing & exit /b 1)
if not exist obj mkdir obj
if not exist obj\test mkdir obj\test
set "SDK="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "SDK=%VULKAN_SDK%\Bin"
if not defined SDK for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "SDK=%%d\Bin"
if not defined SDK goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
set "BAD="
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%SDK%\glslc.exe" --target-env=vulkan1.3 -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || set BAD=1
)
if defined BAD (echo BUILD FAILED: shader did not compile & exit /b 1)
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
set "CLF=/nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /wd4838 /wd4505 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /D_WIN32_WINNT=0x0A00 /Ivkheaders /Isrc"
set "TODO="
if exist obj\autotest set /p TODO=<obj\autotest
if not "!TODO:nodes=!"=="!TODO!" call :nodes
if not exist src\main.cpp (echo NO PROGRAM YET & exit /b 1)
call :unlock ggshaders.exe
rc /nologo /fo obj\ggshaders.res src\ggshaders.rc >nul || (echo BUILD FAILED: resources & exit /b 1)
cl %CLF% /Foobj\ /Feggshaders.exe src\main.cpp obj\ggshaders.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib ole32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
call :unlock ggshaders.exe
windres -I src src\ggshaders.rc -O coff -o obj\ggshaders.res.o || (echo BUILD FAILED: resources & exit /b 1)
g++ -std=c++17 -O2 -static -mwindows -DNOMINMAX -D_WIN32_WINNT=0x0A00 -Ivkheaders -Isrc -o ggshaders.exe src/main.cpp obj\ggshaders.res.o -lgdi32 -luser32 -lshell32 -lole32 -luuid
goto done
:nodes
rem Every node by itself through our own compiler, then through the tools of the Vulkan SDK
cl %CLF% /Foobj\test\ /Feobj\check.exe src\check.cpp >obj\check_build.log 2>&1 || (type obj\check_build.log & exit /b 1)
if exist obj\check rmdir /s /q obj\check
mkdir obj\check
obj\check.exe >obj\check.log 2>&1
type obj\check.log
if not defined SDK exit /b 0
set /a VBAD=0
if exist obj\check_val.log del obj\check_val.log
for %%f in (obj\check\*.spv) do (
  "%SDK%\spirv-val.exe" --target-env vulkan1.3 "%%f" >obj\one.log 2>&1 || (
    set /a VBAD+=1
    if !VBAD! LEQ 25 (echo VAL %%~nxf & type obj\one.log)
  )
)
echo SPIRV-VAL FAILURES: !VBAD!
set /a GBAD=0
for %%f in (obj\check\*.frag obj\check\*.vert) do (
  "%SDK%\glslc.exe" --target-env=vulkan1.3 -o NUL "%%f" >obj\one.log 2>&1 || (
    set /a GBAD+=1
    if !GBAD! LEQ 25 (echo GLSLC %%~nxf & type obj\one.log)
  )
)
echo GLSLC FAILURES: !GBAD!
exit /b 0
:unlock
rem A running copy keeps its exe locked, but Windows still lets it be renamed: move it into obj\ so the build can write a new one.
if not exist "%~1" exit /b 0
2>nul (>>"%~1" call ) && exit /b 0
set /a "N=%RANDOM%"
move /y "%~1" "obj\%~n1.running%N%.exe" >nul 2>nul
exit /b 0
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
rem Developer self-test: only when obj\autotest exists (obj\ is never committed). It runs without showing a window.
rem The words in that file say what to do.
if not exist obj\autotest goto ship
if not exist obj\test_results mkdir obj\test_results
copy /y ggshaders.exe obj\ggshaders_test.exe >nul
start "" /wait obj\ggshaders_test.exe --test !TODO!
if not "!ERRORLEVEL!"=="0" echo THE SELF-TEST REPORTED A FAILURE: !ERRORLEVEL!
type obj\test_results\ggshaders.log
if not "!TODO:harness=!"=="!TODO!" call :harness
:ship
call :unlock ggshaders_prebuilt.exe
copy /y ggshaders.exe ggshaders_prebuilt.exe >nul || (echo BUILD FAILED: could not copy ggshaders_prebuilt.exe & exit /b 1)
for %%s in (ggshaders_prebuilt.exe) do echo PREBUILT SIZE %%~zs bytes
echo BUILD OK
exit /b 0
:harness
rem Exported effects, built into a program of their own the way somebody else would do it
if exist obj\test_results\exports rmdir /s /q obj\test_results\exports
xcopy /e /i /q /y obj\exports obj\test_results\exports >nul
cl %CLF% /Iobj\test_results\exports /Foobj\test\ /Feobj\harness.exe src\harness.cpp /link user32.lib >obj\harness_build.log 2>&1 || (echo HARNESS DID NOT BUILD & type obj\harness_build.log & exit /b 1)
obj\harness.exe
if errorlevel 1 echo THE HARNESS REPORTED A FAILURE
exit /b 0
