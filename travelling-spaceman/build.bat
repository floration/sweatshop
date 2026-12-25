@echo off
rem Builds travelling-spaceman.exe with whatever C++ compiler this PC has: Visual Studio or its Build Tools first, then g++.
rem With the Vulkan SDK installed the shaders are recompiled into src\spv first; otherwise the committed ones are used.
rem After building, the solver goes through every island (--selftest). If one can't be solved, the build fails.
rem   gen.req    look for new islands instead (writes src\islands.inc). Holds the seconds, then the first and last island, then "again" to forget the old ones
rem   shots.req  also render screenshots into shots\, without a window
setlocal
cd /d "%~dp0"
set "NAME=travelling-spaceman"
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
if not exist src\base.h copy /y ..\banban\src\base.h src\base.h >nul
if not exist obj mkdir obj
if not exist src\spv mkdir src\spv
if exist gen.req goto compiler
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
if exist gen.req (
  cl %CF% /Feobj\gen.exe src\gen.cpp || goto done
  goto gen
)
echo Building with Visual C++
cl %CF% /Fe%NAME%.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
if exist gen.req (
  g++ -std=c++17 -O2 -static -o obj/gen.exe src/gen.cpp || goto done
  goto gen
)
g++ -std=c++17 -O2 -static -mwindows -DNOMINMAX -Ivkheaders -o %NAME%.exe src/main.cpp -lwinmm -lgdi32 -luser32
goto done
:gen
set /p ARGS=<gen.req
del gen.req
obj\gen.exe %ARGS% || (echo SEARCH FAILED & exit /b 1)
echo SEARCH DONE
exit /b 0
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
if exist wait.req (del wait.req & ping -n 570 127.0.0.1 >nul & exit /b 0)
if exist obj\selftest.txt del obj\selftest.txt
start "" /wait /low %NAME%.exe --selftest
if errorlevel 1 (
  if exist obj\selftest.txt type obj\selftest.txt
  echo BUILD FAILED: an island did not pass
  exit /b 1
)
type obj\selftest.txt
if exist shots.req (
  start "" /wait /low %NAME%.exe --shots
  if errorlevel 1 (type obj\shots.log & echo BUILD FAILED: the screenshots did not render & exit /b 1)
  del shots.req
  type obj\shots.log
)
copy /y %NAME%.exe %NAME%_prebuilt.exe >nul || (echo BUILD FAILED: could not copy %NAME%_prebuilt.exe & exit /b 1)
for %%f in (%NAME%_prebuilt.exe) do echo PREBUILT SIZE %%~zf
echo BUILD OK
exit /b 0
