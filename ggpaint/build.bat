@echo off
rem Builds ggpaint.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem Khronos' Vulkan headers are vendored in vkheaders\ (first build copies them from ..\murk when missing)
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
rem The UI font (goochie's Determination) is baked into the exe as the byte list src\font_determination.inc
if not exist assets mkdir assets
if not exist assets\determination.ttf if exist ..\mindfuck-sp\assets\determination.ttf copy /y ..\mindfuck-sp\assets\determination.ttf assets\determination.ttf >nul
if exist assets\determination.ttf if not exist src\font_determination.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\determination.ttf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_determination.inc', $s.ToString())"
if not exist src\font_determination.inc echo 0, > src\font_determination.inc
rem goochie: the UI font is now W95font (regular for most of the UI, bold where the UI was bold), from uploads\
if not exist assets\w95font.otf if exist uploads\W95font.otf copy /y uploads\W95font.otf assets\w95font.otf >nul
if not exist assets\w95font-bold.otf if exist uploads\W95font-Bold.otf copy /y uploads\W95font-Bold.otf assets\w95font-bold.otf >nul
if exist assets\w95font.otf if not exist src\font_w95.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\w95font.otf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_w95.inc', $s.ToString())"
if exist assets\w95font-bold.otf if not exist src\font_w95bold.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\w95font-bold.otf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_w95bold.inc', $s.ToString())"
if not exist src\font_w95.inc echo 0, > src\font_w95.inc
if not exist src\font_w95bold.inc echo 0, > src\font_w95bold.inc
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.0 -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
:compiler
if not exist src\spv\screen.frag.inc (echo BUILD FAILED: src\spv is missing and no glslc was found & exit /b 1)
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
rem the old exe goes first, so a failed compile can never leave a stale one to be copied as the prebuilt
if exist ggpaint.exe del /q ggpaint.exe
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /utf-8 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Isrc /Foobj\ /Feggpaint.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib ws2_32.lib || (echo BUILD FAILED & exit /b 1)
if not exist ggpaint.exe (echo BUILD FAILED: no ggpaint.exe & exit /b 1)
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
if exist ggpaint.exe del /q ggpaint.exe
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -Isrc -o ggpaint.exe src/main.cpp -lgdi32 -luser32 -lshell32 -lws2_32 || (echo BUILD FAILED & exit /b 1)
if not exist ggpaint.exe (echo BUILD FAILED: no ggpaint.exe & exit /b 1)
goto done
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
copy /y ggpaint.exe ggpaint_prebuilt.exe >nul || (echo BUILD FAILED: could not copy ggpaint_prebuilt.exe & exit /b 1)
rem Developer self test: only runs when obj\autotest exists (obj\ is never committed). Screenshots go to test_results\.
if exist obj\autotest (
  if not exist test_results mkdir test_results
  start /wait "" ggpaint.exe --selftest
  type test_results\selftest.log
)
rem The custom artwork (src\artwork.h) is never in ggpaint.exe. To repaint it, create obj\makeart: the next build also
rem makes the developer exe ggpaint_art.exe with it, runs it once (it writes art\ and test_results\), and removes obj\makeart.
rem obj\checkart only compiles ggpaint_art.exe (to check artwork.h still builds) and is removed too.
set "ARTRUN="
if exist obj\makeart set "ARTRUN=1"
if exist obj\makeart goto artbuild
if exist obj\checkart goto artbuild
goto artdone
:artbuild
if not exist test_results mkdir test_results
if not exist obj\art mkdir obj\art
where cl >nul 2>nul && goto artmsvc
g++ -std=c++17 -O2 -static -mwindows -DGG_ARTWORK -Ivkheaders -Isrc -o ggpaint_art.exe src/main.cpp -lgdi32 -luser32 -lshell32 -lws2_32 || (echo BUILD FAILED: artwork build & exit /b 1)
goto artrun
:artmsvc
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /utf-8 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /DGG_ARTWORK /Ivkheaders /Isrc /Foobj\art\ /Feggpaint_art.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib ws2_32.lib || (echo BUILD FAILED: artwork build & exit /b 1)
:artrun
if exist obj\checkart del /q obj\checkart
echo artwork build OK
if not defined ARTRUN goto artdone
start /wait "" ggpaint_art.exe --artwork
type test_results\artwork.log
del /q obj\makeart
:artdone
echo BUILD OK
exit /b 0
