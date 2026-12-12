@echo off
rem Builds potark.exe and potark_server.exe. Visual Studio (or its Build Tools) first, then g++.
rem The shaders are embedded as SPIR-V from src\spv\*.inc. If the Vulkan SDK's glslc is found they
rem are recompiled from shaders\ first; without it the committed .inc files are used as they are.
setlocal
cd /d "%~dp0"

rem Vulkan headers are vendored in vkheaders\ (the same Khronos headers murk uses).
if not exist vkheaders\vulkan\vulkan_core.h (
  if exist ..\murk\vkheaders\vulkan\vulkan_core.h (
    xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
  ) else (
    echo Missing vkheaders\ & goto fail
  )
)

rem ---- shaders -> src\spv\*.inc ----
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /f "delims=" %%g in ('where glslc 2^>nul') do if not defined GLSLC set "GLSLC=%%g"
if not defined GLSLC (
  if not exist src\spv\scene.frag.inc (echo No glslc and no embedded shaders in src\spv & goto fail)
  echo glslc not found, using the embedded SPIR-V in src\spv
  goto compile
)
echo Compiling shaders with %GLSLC%
if not exist src\spv mkdir src\spv
"%GLSLC%" -O shaders\fullscreen.vert -mfmt=c -o src\spv\fullscreen.vert.inc || goto fail
"%GLSLC%" -O shaders\scene.frag -mfmt=c -o src\spv\scene.frag.inc || goto fail
"%GLSLC%" -O shaders\vis.vert -mfmt=c -o src\spv\vis.vert.inc || goto fail
"%GLSLC%" -O shaders\vis.frag -mfmt=c -o src\spv\vis.frag.inc || goto fail
"%GLSLC%" -O -DNEARPASS shaders\vis.vert -mfmt=c -o src\spv\visnear.vert.inc || goto fail
"%GLSLC%" -O -DNEARPASS shaders\vis.frag -mfmt=c -o src\spv\visnear.frag.inc || goto fail

:compile
set CLIENT=src\main.cpp src\game.cpp src\lattice.cpp src\maps.cpp src\audio.cpp src\vkr.cpp src\client.cpp src\menu.cpp src\net.cpp src\platform_win32.cpp
set SERVER=src\server.cpp src\game.cpp src\lattice.cpp src\maps.cpp src\net.cpp
where cl >nul 2>nul && goto msvc
set "VSI=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
if not exist "%VSI%\vswhere.exe" goto gcc
set "VS="
pushd "%VSI%"
for /f "usebackq delims=" %%i in (`.\vswhere.exe -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
popd
if not defined VS goto gcc
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
where cl >nul 2>nul || goto gcc

:msvc
echo Building with Visual C++
if not exist obj\client mkdir obj\client
if not exist obj\server mkdir obj\server
set CLFLAGS=/nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /wd4146 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Isrc\spv
cl %CLFLAGS% /Foobj\client\ /Fepotark.exe %CLIENT% /link /SUBSYSTEM:CONSOLE user32.lib gdi32.lib winmm.lib ws2_32.lib || goto fail
cl %CLFLAGS% /Foobj\server\ /Fepotark_server.exe %SERVER% /link /SUBSYSTEM:CONSOLE winmm.lib ws2_32.lib || goto fail
goto done

:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
set GFLAGS=-std=c++17 -O2 -Wall -Wno-missing-field-initializers -Wno-class-memaccess -Ivkheaders -Isrc/spv
g++ %GFLAGS% %CLIENT% -o potark.exe -static -luser32 -lgdi32 -lwinmm -lws2_32 || goto fail
g++ %GFLAGS% %SERVER% -o potark_server.exe -static -lws2_32 -lwinmm || goto fail
goto done

:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
goto fail

:done
copy /y potark.exe potark_prebuilt.exe >nul || goto fail
copy /y potark_server.exe potark_server_prebuilt.exe >nul || goto fail
for %%f in (potark_prebuilt.exe potark_server_prebuilt.exe) do echo %%f: %%~zf bytes
echo BUILD OK
exit /b 0

:fail
echo BUILD FAILED
exit /b 1
