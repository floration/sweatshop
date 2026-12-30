@echo off
rem Builds ggcanvas.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem With the self-test on, everything runs at the lowest priority on 10 threads at most, so the PC stays usable meanwhile
if exist obj\autotest if not defined GG_EASY (
  set GG_EASY=1
  start "" /b /wait /low /affinity 3FF cmd /c .\build.bat
  goto :eof
)
rem Khronos' Vulkan headers are vendored in vkheaders\ (the first build copies them from a sibling project when missing)
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
rem The font (Chopin Light) is baked into the exe as the byte list src\font_chopin.inc
if not exist assets mkdir assets
if not exist assets\Chopin-Light.ttf if exist uploads\Chopin-Light.ttf copy /y uploads\Chopin-Light.ttf assets\Chopin-Light.ttf >nul
if not exist src\font_chopin.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\Chopin-Light.ttf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_chopin.inc', $s.ToString())"
if not exist src\font_chopin.inc (echo BUILD FAILED: no font & exit /b 1)
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
for %%f in (shaders\*.vert shaders\*.frag shaders\*.comp) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
rem The sculpting mode has its own, and shares ui.vert with the painting side
if not exist src\spv\sculpt mkdir src\spv\sculpt
for %%f in (shaders\sculpt\*.frag shaders\sculpt\*.comp) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -o "src\spv\sculpt\%%~nxf.inc" "%%f" || goto shaderfail
)
:compiler
if not exist src\spv\stroke.comp.inc (echo BUILD FAILED: no compiled shaders and no glslc found & exit /b 1)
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
call :unlock ggcanvas.exe
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /wd4838 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /D_WIN32_WINNT=0x0A00 /Ivkheaders /Foobj\ /Feggcanvas.exe /MP2 src\main.cpp src\sculpt\sculpt.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib comdlg32.lib shell32.lib ws2_32.lib winhttp.lib crypt32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
if not exist obj mkdir obj
call :unlock ggcanvas.exe
g++ -std=c++17 -O2 -static -mwindows -DNOMINMAX -D_WIN32_WINNT=0x0A00 -Ivkheaders -o ggcanvas.exe src/main.cpp src/sculpt/sculpt.cpp -lgdi32 -luser32 -lcomdlg32 -lshell32 -lws2_32 -lwinhttp -lcrypt32
goto done
:unlock
rem A running copy keeps its exe locked, but Windows still lets it be renamed: move it into obj\ so the build can write a new one.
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
rem Developer self-test: only runs when obj\autotest exists (obj\ is never committed). It uses a hidden window, measures the
rem paint against how real paint behaves, and leaves pictures and a log in test_results\.
rem With the word "demo" in that file it paints the landscape in src\demo.h instead.
rem The word "evening" paints the one in src\demo2.h, with mouse motion ("evening coarse" does it on a coarser grid, much faster).
rem "sculpt tools ui" runs those parts of the sculpting mode's own test (src\sculpt\test.h lists them).
if not exist obj\autotest goto ship
findstr /b /c:sculpt obj\autotest >nul && goto sculpt
findstr /c:masters obj\autotest >nul && goto masters
findstr /c:evening obj\autotest >nul && goto evening
findstr /c:demo obj\autotest >nul && goto demo
start "" /wait ggcanvas.exe --test
type test_results\ggcanvas.log
goto ship
:demo
start "" /wait ggcanvas.exe --test=15
type test_results\part15.log
goto ship
:sculpt
set /p "WHICH=" <obj\autotest
start "" /wait ggcanvas.exe --%WHICH%
if errorlevel 1 echo THE SCULPTING TEST REPORTED A FAILURE
type test_results\sculpt.log
goto ship
:masters
set /p "WHICH=" <obj\autotest
del /q test_results\part34?.log 2>nul
start "" /wait ggcanvas.exe --test=340 %WHICH%
type test_results\part34?.log
goto ship
:evening
set "GRID=--fine"
findstr /c:coarse obj\autotest >nul && set "GRID=--coarse"
start "" /wait ggcanvas.exe --test=22 %GRID%
if errorlevel 1 echo THE PAINTING RUN REPORTED A FAILURE
type test_results\part22.log
:ship
if exist paintings\happy_little_trees.ggcanvas for %%s in (paintings\happy_little_trees.ggcanvas ggcanvas.exe) do echo %%s: %%~zs bytes
call :unlock ggcanvas_prebuilt.exe
copy /y ggcanvas.exe ggcanvas_prebuilt.exe >nul || (echo BUILD FAILED: could not copy ggcanvas_prebuilt.exe & exit /b 1)
echo BUILD OK
exit /b 0
