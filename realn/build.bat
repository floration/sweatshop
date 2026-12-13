@echo off
rem Builds realn.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem If the Vulkan SDK's glslc is installed, the shaders are recompiled into src\spv first; otherwise the committed ones are used.
setlocal
cd /d "%~dp0"
rem The vendored Vulkan headers and the starting SPIR-V come from a sibling project the first time (they are committed afterwards).
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\beamr\vkheaders xcopy /e /i /q /y ..\beamr\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
if not exist src\spv mkdir src\spv
if not exist src\spv\shape.vert.inc if exist ..\beamr\src\spv\shape.vert.inc copy /y ..\beamr\src\spv\shape.vert.inc src\spv\ >nul
if not exist src\spv\shape.frag.inc if exist ..\beamr\src\spv\shape.frag.inc copy /y ..\beamr\src\spv\shape.frag.inc src\spv\ >nul
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
for %%f in (shaders\*.vert shaders\*.frag) do (
  "%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -o "src\spv\%%~nxf.inc" "%%f" || goto shaderfail
)
:compiler
if not exist src\spv\shape.frag.inc (echo BUILD FAILED: no SPIR-V and no glslc & exit /b 1)
rem A running game locks its exe; Windows still lets a running exe be renamed, so move locked ones aside.
del /q realn_old*.exe >nul 2>nul
if exist realn.exe del /q realn.exe >nul 2>nul
if exist realn.exe ren realn.exe realn_old%RANDOM%.exe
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
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Ferealn.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib ws2_32.lib advapi32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o realn.exe src/main.cpp -lwinmm -lgdi32 -luser32 -lws2_32 -ladvapi32
goto done
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
if exist realn_prebuilt.exe del /q realn_prebuilt.exe >nul 2>nul
if exist realn_prebuilt.exe ren realn_prebuilt.exe realn_oldpre%RANDOM%.exe
copy /y realn.exe realn_prebuilt.exe >nul || (echo BUILD FAILED: could not copy realn_prebuilt.exe & exit /b 1)
echo BUILD OK
exit /b 0
