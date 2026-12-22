@echo off
rem Builds gqpaint.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem leftovers from forking ggpaint: this folder builds gqpaint.exe
if exist ggpaint.exe del /q ggpaint.exe
if exist ggpaint_prebuilt.exe del /q ggpaint_prebuilt.exe
rem Khronos' Vulkan headers are vendored in vkheaders\ (first build copies them from ..\murk when missing)
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
rem The UI font (goochie's Determination) is baked into the exe as the byte list src\font_determination.inc
if not exist assets mkdir assets
if not exist assets\determination.ttf if exist ..\mindfuck-sp\assets\determination.ttf copy /y ..\mindfuck-sp\assets\determination.ttf assets\determination.ttf >nul
if exist assets\determination.ttf if not exist src\font_determination.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\determination.ttf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_determination.inc', $s.ToString())"
if not exist src\font_determination.inc echo 0, > src\font_determination.inc
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.0 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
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
if exist gqpaint.exe del /q gqpaint.exe
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /utf-8 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Isrc /Foobj\ /Fegqpaint.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib || (echo BUILD FAILED & exit /b 1)
if not exist gqpaint.exe (echo BUILD FAILED: no gqpaint.exe & exit /b 1)
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
if exist gqpaint.exe del /q gqpaint.exe
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -Isrc -o gqpaint.exe src/main.cpp -lgdi32 -luser32 -lshell32 || (echo BUILD FAILED & exit /b 1)
if not exist gqpaint.exe (echo BUILD FAILED: no gqpaint.exe & exit /b 1)
goto done
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
copy /y gqpaint.exe gqpaint_prebuilt.exe >nul || (echo BUILD FAILED: could not copy gqpaint_prebuilt.exe & exit /b 1)
rem Developer self test: only runs when obj\autotest exists (obj\ is never committed). Screenshots go to test_results\.
rem The interface scale / button check (--uitest) and the lab tools check (--labtest) run next to it, with their own logs.
if exist obj\autotest (
  if not exist test_results mkdir test_results
  powershell -NoProfile -Command "$p = '--selftest','--uitest','--labtest' | ForEach-Object { Start-Process .\gqpaint.exe $_ -PassThru }; $p | Wait-Process"
  type test_results\selftest.log
  type test_results\uitest.log
  type test_results\labtest.log
)
echo BUILD OK
exit /b 0
