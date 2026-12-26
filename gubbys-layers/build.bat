@echo off
rem Builds gubbys-layers.exe with whatever C++ compiler this PC has: Visual Studio or its Build Tools first, then g++.
rem With the Vulkan SDK installed the shaders are recompiled into src\spv first; otherwise the committed ones are used.
rem   bot.req    only let the bot play the whole game (holds the hours), result in obj\bot.txt
rem   shots.req  also render screenshots into shots\, without a window
setlocal
cd /d "%~dp0"
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
if not exist obj mkdir obj
if not exist src\spv mkdir src\spv
if exist bot.req goto compiler
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders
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
set "CF=/nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /DNOMINMAX /Ivkheaders /Foobj\"
if exist bot.req (
  cl %CF% /Feobj\bot.exe src\bot.cpp || goto done
  goto bot
)
echo Building with Visual C++
rc /nologo /i src /fo obj\assets.res src\assets.rc || goto done
cl %CF% /Fegubbys-layers.exe src\main.cpp obj\assets.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
if exist bot.req (
  g++ -std=c++17 -O2 -static -DNOMINMAX -o obj/bot.exe src/bot.cpp || goto done
  goto bot
)
windres -I src src/assets.rc -O coff -o obj/assets.o || goto done
g++ -std=c++17 -O2 -static -mwindows -DNOMINMAX -Ivkheaders -o gubbys-layers.exe src/main.cpp obj/assets.o -lwinmm -lgdi32 -luser32
goto done
:bot
set "HRS=80"
for %%f in (bot.req) do if %%~zf gtr 0 set /p HRS=<bot.req
del bot.req
obj\bot.exe %HRS% >obj\bot.txt
type obj\bot.txt
echo BOT DONE
exit /b 0
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
start "" /wait /low gubbys-layers.exe --selftest
set "RC=%errorlevel%"
type obj\test.log
rem a crash gives a negative number, which "if errorlevel 1" would let through
if not "%RC%"=="0" (echo BUILD FAILED: the self test stopped with %RC% & exit /b 1)
findstr /c:"SELFTEST OK" obj\test.log >nul || (echo BUILD FAILED: the self test did not finish & exit /b 1)
if exist shots.req (
  start "" /wait /low gubbys-layers.exe --shots
  type obj\shots.log
  findstr /c:"SHOTS OK" obj\shots.log >nul || (echo BUILD FAILED: the screenshots did not render & exit /b 1)
  del shots.req
)
copy /y gubbys-layers.exe gubbys-layers_prebuilt.exe >nul || (echo BUILD FAILED: could not copy gubbys-layers_prebuilt.exe & exit /b 1)
for %%f in (gubbys-layers_prebuilt.exe) do echo PREBUILT SIZE %%~zf
echo BUILD OK
exit /b 0
