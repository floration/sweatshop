@echo off
rem Makes the single-file Cocaine Diesel exes. Whichever of these is missing gets made, so delete one to redo it:
rem   cocainediesel_prebuilt.exe          the custom build, packed from the cocainediesel folder as it is
rem   cocainediesel_vanilla_prebuilt.exe  the original game, compiled from a clone of its repository in obj\vanilla:
rem                                       git clone --depth 1 https://github.com/mikejsavage/cocainediesel obj/vanilla
rem Needs Visual Studio or its Build Tools, and the Vulkan SDK for vanilla's shaders.
setlocal
cd /d "%~dp0"
where cl >nul 2>nul && goto msvc
set "VSI=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
if not exist "%VSI%\vswhere.exe" goto none
set "VS="
for /f "usebackq delims=" %%i in (`"%VSI%\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS goto none
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
where cl >nul 2>nul || goto none
:msvc
if not exist obj mkdir obj

if exist cocainediesel_prebuilt.exe goto vanilla
set "GAME=cocainediesel"
set "OUT=cocainediesel"
set "INSTALL=CocaineDiesel"
goto pack

:vanilla
if exist cocainediesel_vanilla_prebuilt.exe goto finished
if not exist obj\vanilla\make.lua (echo obj\vanilla is missing, see the top of this file & goto fail)
rem the Windows SDK's dxc can't make Vulkan shaders, so the Vulkan SDK's has to come first
set "VKBIN="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\dxc.exe" set "VKBIN=%VULKAN_SDK%\Bin"
if not defined VKBIN for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\dxc.exe" set "VKBIN=%%d\Bin"
if not defined VKBIN (echo The Vulkan SDK is missing, its dxc is needed for the shaders & goto fail)
set "PATH=%VKBIN%;%PATH%"
pushd obj\vanilla
echo Compiling the original game
ggbuild\lua.exe make.lua release > build.ninja || (popd & goto fail)
start "" /b /low /wait ggbuild\ninja.exe -j 10 > ..\vanilla.log 2>&1
set "RESULT=%errorlevel%"
popd
if not "%RESULT%"=="0" (findstr /i "error FAILED" obj\vanilla.log & goto fail)
type obj\vanilla\source\qcommon\gitversion.h
copy /y obj\vanilla\release\client.exe obj\vanilla\client.exe >nul || goto fail
copy /y obj\vanilla\release\server.exe obj\vanilla\server.exe >nul || goto fail
if not exist obj\vanilla\base\shaders\standard.vert.spv (echo The shaders are missing & goto fail)
set "GAME=obj\vanilla"
set "OUT=cocainediesel_vanilla"
set "INSTALL=CocaineDieselVanilla"

:pack
echo Building the launcher for %OUT%
rc /nologo /fo obj\launcher.res launcher\launcher.rc || goto fail
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /D_CRT_SECURE_NO_WARNINGS /DINSTALL_NAME=\"%INSTALL%\" /Foobj\ /Feobj\launcher.exe launcher\main.cpp obj\launcher.res /link /SUBSYSTEM:WINDOWS user32.lib shell32.lib ole32.lib comctl32.lib cabinet.lib || goto fail
echo DLLs the game itself needs:
dumpbin /nologo /dependents %GAME%\client.exe | findstr /i ".dll"
echo Packing the game
start "" /wait obj\launcher.exe --pack %GAME% %OUT%.exe
set "RESULT=%errorlevel%"
type obj\launcher.log
if not "%RESULT%"=="0" goto fail
start "" /wait %OUT%.exe --selftest %GAME% obj\selftest
set "RESULT=%errorlevel%"
type obj\launcher.log
if not "%RESULT%"=="0" goto fail
for %%f in (%OUT%.exe) do if %%~zf geq 100000000 (echo Too big for GitHub: %%~zf bytes & goto fail)
copy /y %OUT%.exe %OUT%_prebuilt.exe >nul || goto fail
for %%f in (%OUT%_prebuilt.exe) do echo PREBUILT SIZE %%~zf bytes
if "%OUT%"=="cocainediesel" goto vanilla

:finished
echo BUILD OK
exit /b 0
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
:fail
echo BUILD FAILED
exit /b 1
