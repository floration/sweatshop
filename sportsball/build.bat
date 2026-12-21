@echo off
rem Builds sportsball.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
rem The Vulkan SDK is NOT needed: compiled shaders live in src\spv\. If glslangValidator is around they are rebuilt.
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj
if not exist src\spv mkdir src\spv
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul

rem ---- shaders (optional step)
set "GLS="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslangValidator.exe" set "GLS=%VULKAN_SDK%\Bin\glslangValidator.exe"
if not defined GLS for %%G in (glslangValidator.exe) do if not "%%~$PATH:G"=="" set "GLS=%%~$PATH:G"
if not defined GLS if exist "C:\VulkanSDK" for /d %%D in ("C:\VulkanSDK\*") do if exist "%%D\Bin\glslangValidator.exe" set "GLS=%%D\Bin\glslangValidator.exe"
set SHADERFAIL=0
if defined GLS (
  echo Compiling shaders
  for %%f in (shaders\*.vert shaders\*.frag) do call :shader %%f
) else echo glslangValidator not found, using the shaders already in src\spv
if "%SHADERFAIL%"=="1" (echo BUILD FAILED: shader errors & exit /b 1)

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
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Ivkheaders /Foobj\ /Fesportsball.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib ws2_32.lib advapi32.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -mwindows -Ivkheaders -o sportsball.exe src/main.cpp -lws2_32 -lwinmm -lgdi32 -luser32 -ladvapi32
goto done
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
copy /y sportsball.exe sportsball_prebuilt.exe >nul || (echo BUILD FAILED: could not copy sportsball_prebuilt.exe & exit /b 1)
rem Developer checks: only run when obj\selftest.flag or obj\tour.flag exist (obj\ is not committed). All parts run at once.
set CHECK=
if exist obj\selftest.flag set CHECK=1
if exist obj\tour.flag set CHECK=1
if defined CHECK (
  del /q obj\t5_*.png obj\t6_*.png obj\check_*.log 2>nul
  start "" /wait sportsball.exe --check --quiet --log obj\check.log
  for %%L in (obj\check_*.log obj\check.log) do type %%L
)
echo BUILD OK
exit /b 0

:shader
set "N=%~nx1"
set "N=%N:.=_%"
"%GLS%" -V --target-env vulkan1.3 --vn spv_%N% -o src\spv\%N%.h "%~1" > obj\glsl.txt
if errorlevel 1 (type obj\glsl.txt & set SHADERFAIL=1)
exit /b 0
