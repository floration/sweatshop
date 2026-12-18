@echo off
rem Builds re.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem There are no shaders: the PS1 GPU is emulated in software and Vulkan only presents the finished picture.
setlocal
cd /d "%~dp0"
rem Khronos' Vulkan headers are vendored in vkheaders\ (first build copies them from ..\murk when missing)
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
rem The UI font (Determination) is baked into the exe as the byte list src\font_determination.inc
if not exist assets mkdir assets
if not exist assets\determination.ttf if exist ..\mindfuck-sp\assets\determination.ttf copy /y ..\mindfuck-sp\assets\determination.ttf assets\determination.ttf >nul
if exist assets\determination.ttf if not exist src\font_determination.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\determination.ttf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_determination.inc', $s.ToString())"
if not exist src\font_determination.inc echo 0, > src\font_determination.inc
rem The in-game font (goochie's atwriter.ttf: the typewriter face for play mode) is baked in the same way
if not exist assets\atwriter.ttf if exist uploads\atwriter.ttf copy /y uploads\atwriter.ttf assets\atwriter.ttf >nul
if exist assets\atwriter.ttf if not exist src\font_atwriter.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\atwriter.ttf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_atwriter.inc', $s.ToString())"
if not exist src\font_atwriter.inc echo 0, > src\font_atwriter.inc
rem The sample scene is baked in too, so the exe alone can recreate scenes\sample.scn when it is missing
powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('scenes\sample.scn'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\sample_scn.inc', $s.ToString())"
if not exist src\sample_scn.inc echo 0, > src\sample_scn.inc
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
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Fere.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib ole32.lib windowscodecs.lib comdlg32.lib uuid.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o re.exe src/main.cpp -luser32 -lgdi32 -lshell32 -lole32 -lwindowscodecs -lcomdlg32 -luuid
goto done
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
copy /y re.exe re_prebuilt.exe >nul || (echo BUILD FAILED: could not copy re_prebuilt.exe & exit /b 1)
rem Developer self test: only runs when obj\autotest exists (obj\ is never committed). Bakes the sample scene and renders frames into test_results\.
if exist obj\autotest (
  .\re.exe --shots scenes\sample.scn
  type test_results\log.txt
)
echo BUILD OK
exit /b 0
