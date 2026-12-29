@echo off
rem Builds diggy.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem Needs ..\ggscapes next to it: its generator is compiled in and grows the plants, stones and machines.
setlocal
cd /d "%~dp0"
if not exist vkheaders\vulkan\vulkan_core.h xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
rem the Vulkan part, math and lettering started as raceway's
for %%f in (base.h render.h ui.h shaders_spv.h) do if not exist src\%%f copy /y ..\raceway\src\%%f src\%%f >nul
for %%f in (world.vert ui.vert ui.frag) do if not exist shaders\%%f copy /y ..\raceway\shaders\%%f shaders\%%f >nul
if not exist obj mkdir obj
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
set "CLF=/nologo /c /std:c++17 /O2 /Gw /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /wd4838 /D_CRT_SECURE_NO_WARNINGS /D_WIN32_WINNT=0x0A00 /Foobj\"
cl %CLF% /DNOMINMAX /I..\ggscapes\src src\models.cpp || goto done
cl %CLF% /Ivkheaders src\main.cpp || goto done
link /nologo /SUBSYSTEM:WINDOWS /OPT:REF /OUT:diggy.exe obj\main.obj obj\models.obj user32.lib gdi32.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -DNOMINMAX -I../ggscapes/src -c -o obj/models.o src/models.cpp || goto done
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o diggy.exe src/main.cpp obj/models.o -lwinmm -lgdi32 -luser32
goto done
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
copy /y diggy.exe diggy_prebuilt.exe >nul || (echo BUILD FAILED: could not copy diggy_prebuilt.exe & exit /b 1)
echo BUILD OK
exit /b 0
