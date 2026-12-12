@echo off
rem Builds potark.exe and potark_server.exe. Visual Studio (or its Build Tools) first, then g++.
rem
rem Shaders: every shader is compiled to raw SPIR-V and spvpack concatenates and compresses the lot
rem into one blob, src\spv\shaders_packed.inc; vkr.cpp decompresses it once at startup with the
rem Windows Compression API (Cabinet.dll). The packed blob is committed so the game builds without
rem the Vulkan SDK; it is only regenerated when both glslc and cl (for spvpack) are present.
rem
rem Size: the MSVC build links /NODEFAULTLIB against the Universal CRT in Windows (ucrtbase.dll) with
rem src\tinycrt.cpp as the entry point, so it carries no static CRT. See tinycrt.cpp / tinymem.c.
setlocal EnableDelayedExpansion
cd /d "%~dp0"

rem Vulkan headers are vendored in vkheaders\ (the same Khronos headers murk uses).
if not exist vkheaders\vulkan\vulkan_core.h (
  if exist ..\murk\vkheaders\vulkan\vulkan_core.h (
    xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
  ) else (
    echo Missing vkheaders\ & goto fail
  )
)
if not exist obj mkdir obj
rem Remove the old per-shader C arrays (replaced by the single packed blob).
for %%f in (fullscreen.vert scene.frag vis.vert vis.frag visnear.vert visnear.frag) do if exist src\spv\%%f.inc del /q src\spv\%%f.inc

rem ---- locate a compiler: Visual C++ (preferred, for the small build) then g++ ----
set COMPILER=none
where cl >nul 2>nul && set COMPILER=cl
if "%COMPILER%"=="none" (
  set "VSI=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
  if exist "!VSI!\vswhere.exe" (
    set "VS="
    pushd "!VSI!"
    for /f "usebackq delims=" %%i in (`.\vswhere.exe -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
    popd
    if defined VS (
      call "!VS!\VC\Auxiliary\Build\vcvars64.bat" >nul
      cd /d "%~dp0"
      where cl >nul 2>nul && set COMPILER=cl
    )
  )
)
if "%COMPILER%"=="none" where g++ >nul 2>nul && set COMPILER=gcc
if "%COMPILER%"=="none" echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools. & goto fail

rem ---- shaders -> src\spv\shaders_packed.inc ----
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /f "delims=" %%g in ('where glslc 2^>nul') do if not defined GLSLC set "GLSLC=%%g"
if not defined GLSLC goto useshaders
if not "%COMPILER%"=="cl" (echo glslc found but no cl for spvpack, using committed packed shaders & goto useshaders)
echo Compiling shaders with %GLSLC%
if not exist src\spv mkdir src\spv
"%GLSLC%" -O shaders\fullscreen.vert -o obj\fullscreen.vert.spv || goto fail
"%GLSLC%" -O shaders\scene.frag -o obj\scene.frag.spv || goto fail
"%GLSLC%" -O shaders\vis.vert -o obj\vis.vert.spv || goto fail
"%GLSLC%" -O shaders\vis.frag -o obj\vis.frag.spv || goto fail
"%GLSLC%" -O -DNEARPASS shaders\vis.vert -o obj\visnear.vert.spv || goto fail
"%GLSLC%" -O -DNEARPASS shaders\vis.frag -o obj\visnear.frag.spv || goto fail
cl /nologo /O2 src\tools\spvpack.c /Feobj\spvpack.exe /Foobj\ /link cabinet.lib >nul || goto fail
obj\spvpack.exe src\spv\shaders_packed.inc obj\fullscreen.vert.spv obj\scene.frag.spv obj\vis.vert.spv obj\vis.frag.spv obj\visnear.vert.spv obj\visnear.frag.spv || goto fail
goto compile
:useshaders
if not exist src\spv\shaders_packed.inc (echo No packed shaders in src\spv and cannot build them & goto fail)
echo Using committed packed shaders in src\spv

:compile
set CLIENT=src\main.cpp src\game.cpp src\lattice.cpp src\maps.cpp src\audio.cpp src\vkr.cpp src\client.cpp src\menu.cpp src\net.cpp src\platform_win32.cpp
set SERVER=src\server.cpp src\game.cpp src\lattice.cpp src\maps.cpp src\net.cpp
if "%COMPILER%"=="gcc" goto gcc

:msvc
echo Building with Visual C++
if not exist obj\client mkdir obj\client
if not exist obj\server mkdir obj\server
rem Small build: optimise for size, no exceptions/RTTI/security cookies, and no static CRT. The exe
rem imports the C runtime from ucrtbase.dll (part of Windows 10/11) and src\tinycrt.cpp starts it.
rem The stack is committed up front so the compiler's stack probes (__chkstk) can be switched off.
set CLFLAGS=/nologo /std:c++17 /O1 /Oi /GS- /Gy /Gw /GR- /EHs-c- /Zc:threadSafeInit- /Gs0x1000000 /MD /W3 /wd4244 /wd4305 /wd4267 /wd4996 /wd4146 /D_CRT_SECURE_NO_WARNINGS /D_HAS_EXCEPTIONS=0 /Ivkheaders /Isrc\spv
set LFLAGS=/NODEFAULTLIB /ENTRY:tiny_start /SUBSYSTEM:CONSOLE /STACK:0x200000,0x200000 /OPT:REF /OPT:ICF /DYNAMICBASE:NO /FIXED /MANIFEST:NO /NOCOFFGRPINFO /IGNORE:4210 ucrt.lib kernel32.lib
cl %CLFLAGS% /Foobj\client\ /Fepotark.exe %CLIENT% src\tinycrt.cpp src\tinymem.c /link %LFLAGS% user32.lib gdi32.lib winmm.lib ws2_32.lib cabinet.lib || goto fail
cl %CLFLAGS% /Foobj\server\ /Fepotark_server.exe %SERVER% src\tinycrt.cpp src\tinymem.c /link %LFLAGS% winmm.lib ws2_32.lib || goto fail
goto done

:gcc
echo Building with g++
set GFLAGS=-std=c++17 -O2 -Wall -Wno-missing-field-initializers -Wno-class-memaccess -Ivkheaders -Isrc/spv
g++ %GFLAGS% %CLIENT% -o potark.exe -static -luser32 -lgdi32 -lwinmm -lws2_32 -lcabinet || goto fail
g++ %GFLAGS% %SERVER% -o potark_server.exe -static -lws2_32 -lwinmm || goto fail
goto done

:done
copy /y potark.exe potark_prebuilt.exe >nul || goto fail
copy /y potark_server.exe potark_server_prebuilt.exe >nul || goto fail
for %%f in (potark_prebuilt.exe potark_server_prebuilt.exe) do echo %%f: %%~zf bytes
echo BUILD OK
exit /b 0

:fail
echo BUILD FAILED
exit /b 1
