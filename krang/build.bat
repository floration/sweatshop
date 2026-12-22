@echo off
rem Builds krang.exe with whatever C++ compiler this PC has: Visual Studio (or its Build Tools) first, then g++.
rem Also: recompiles shaders\ into src\spv\ if the Vulkan SDK is installed (otherwise the committed SPIR-V is used),
rem builds + runs obj\verify.exe, which solves every puzzle and walks the hub, and has the game play itself through.
setlocal
cd /d "%~dp0"
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\hangtown\vkheaders xcopy /e /i /q ..\hangtown\vkheaders vkheaders >nul
if not exist obj mkdir obj
if not exist src\spv mkdir src\spv

set "GLSLV="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslangValidator.exe" set "GLSLV=%VULKAN_SDK%\Bin\glslangValidator.exe"
if not defined GLSLV for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslangValidator.exe" set "GLSLV=%%d\Bin\glslangValidator.exe"
if defined GLSLV (
  echo Compiling shaders
  "%GLSLV%" -V --target-env vulkan1.3 --quiet --vn spv_world_vert -o src\spv\world_vert.h shaders\world.vert || (echo BUILD FAILED: shader & exit /b 1)
  "%GLSLV%" -V --target-env vulkan1.3 --quiet --vn spv_world_frag -o src\spv\world_frag.h shaders\world.frag || (echo BUILD FAILED: shader & exit /b 1)
)

set "CF=/nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS"
where cl >nul 2>nul && goto msvc
set "VSI=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
if not exist "%VSI%\vswhere.exe" goto gcc
set "VS="
pushd "%VSI%"
for /f "usebackq delims=" %%i in (`.\vswhere.exe -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
popd
if not defined VS goto gcc
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
where cl >nul 2>nul || goto gcc
:msvc
echo Building with Visual C++
if exist obj\forge.txt goto forge
if exist obj\emit.txt goto emit
rem the checker and the game do not depend on each other's output while compiling, except for par.h, so verify runs first
cl %CF% /Foobj\ /Feobj\verify.exe src\verify.cpp >obj\verify_build.log || (type obj\verify_build.log & echo BUILD FAILED: verify & exit /b 1)
obj\verify.exe || (echo BUILD FAILED: a puzzle or the hub does not check out & exit /b 1)
cl %CF% /Ivkheaders /Foobj\ /Fekrang.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib shell32.lib
goto done
:forge
rem level design workbench: searches for the layouts in src\jobs.txt that src\forged.txt does not have yet, and stops there
cl %CF% /Foobj\ /Feobj\forge.exe src\forge.cpp || exit /b 1
set /p SECS=<obj\forge.txt
del obj\forge.txt
obj\forge.exe search %SECS%
echo FORGE DONE
exit /b 0
:emit
cl %CF% /Foobj\ /Feobj\forge_emit.exe src\forge.cpp || exit /b 1
del obj\emit.txt
obj\forge_emit.exe emit
exit /b
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -o obj/verify.exe src/verify.cpp -pthread || (echo BUILD FAILED: verify & exit /b 1)
obj\verify.exe || (echo BUILD FAILED: a puzzle or the hub does not check out & exit /b 1)
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o krang.exe src/main.cpp -lwinmm -lgdi32 -luser32 -lshell32
goto done
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
start "" /wait krang.exe --selftest
if errorlevel 1 (type obj\selftest.txt & echo BUILD FAILED: the game could not be played through & exit /b 1)
type obj\selftest.txt
copy /y krang.exe krang_prebuilt.exe >nul || (echo BUILD FAILED: could not copy krang_prebuilt.exe & exit /b 1)
if exist obj\shots.txt (
  for /f "usebackq delims=" %%a in ("obj\shots.txt") do start "" /wait krang.exe %%a
)
echo BUILD OK
exit /b 0
