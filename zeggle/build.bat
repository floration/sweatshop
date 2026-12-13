@echo off
rem Builds zeggle.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem The vendored Vulkan headers come from a sibling project the first time (they are committed afterwards).
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\hearsay\vkheaders xcopy /e /i /q /y ..\hearsay\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
rem The pixel font is embedded as a resource; take it from uploads\ the first time (assets\ is committed).
if not exist assets mkdir assets
if not exist assets\Early_GameBoy.ttf if exist uploads\Early_GameBoy.ttf copy /y uploads\Early_GameBoy.ttf assets\ >nul
if not exist assets\Early_GameBoy.ttf (echo BUILD FAILED: assets\Early_GameBoy.ttf missing & exit /b 1)
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
if not exist src\spv mkdir src\spv
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
:compiler
rem A running game locks its exe; Windows still lets a running exe be renamed, so move locked ones aside.
del /q zeggle_old*.exe >nul 2>nul
if exist zeggle.exe del /q zeggle.exe >nul 2>nul
if exist zeggle.exe ren zeggle.exe zeggle_old%RANDOM%.exe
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
rc /nologo /fo obj\zeggle.res src\zeggle.rc || (echo BUILD FAILED: resource compile & exit /b 1)
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Fezeggle.exe src\main.cpp obj\zeggle.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
if not exist obj mkdir obj
windres src/zeggle.rc -O coff -o obj/zeggle_res.o || (echo BUILD FAILED: resource compile & exit /b 1)
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o zeggle.exe src/main.cpp obj/zeggle_res.o -lwinmm -lgdi32 -luser32
goto done
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
if exist zeggle_prebuilt.exe del /q zeggle_prebuilt.exe >nul 2>nul
if exist zeggle_prebuilt.exe ren zeggle_prebuilt.exe zeggle_oldpre%RANDOM%.exe
copy /y zeggle.exe zeggle_prebuilt.exe >nul || (echo BUILD FAILED: could not copy zeggle_prebuilt.exe & exit /b 1)
echo BUILD OK
exit /b 0
