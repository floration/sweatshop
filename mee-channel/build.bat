@echo off
rem Builds mee-channel.exe (HEARTWOOD) with whatever C++ compiler this PC has: Visual Studio or its Build Tools first, then g++.
rem With the Vulkan SDK installed the shaders are recompiled into src\spv first; otherwise the committed ones are used.
rem After building, a bot fells every marked tree (mee-channel.exe --selftest). If one won't come down, the build fails.
setlocal
cd /d "%~dp0"
set "NAME=mee-channel"
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\murk\vkheaders xcopy /e /i /q /y ..\murk\vkheaders vkheaders >nul
if not exist vkheaders\vulkan\vulkan_core.h (echo BUILD FAILED: vkheaders missing & exit /b 1)
if not exist obj mkdir obj
if not exist src\spv mkdir src\spv
set "GLSLC="
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "GLSLC=%VULKAN_SDK%\Bin\glslc.exe"
if not defined GLSLC for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "GLSLC=%%d\Bin\glslc.exe"
if not defined GLSLC goto compiler
echo Compiling shaders  %time%
for %%f in (shaders\*.vert shaders\*.frag) do call :shader "%%f" || goto shaderfail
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
echo Building with Visual C++  %time%
cl /nologo /std:c++17 /O2 /fp:fast /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /DNOMINMAX /Ivkheaders /Foobj\ /Fe%NAME%.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
g++ -std=c++17 -O2 -static -mwindows -DNOMINMAX -Ivkheaders -o %NAME%.exe src/main.cpp -lwinmm -lgdi32 -luser32
goto done
rem An error in a shader (exit code 1 and up) fails right away. A crash of the compiler itself, as on a PC that is out of
rem memory, gets a few more tries with a pause.
:shader
set "TRIES=0"
:again
"%GLSLC%" --target-env=vulkan1.3 -O -mfmt=c -o "src\spv\%~nx1.inc" %1
set "CODE=%errorlevel%"
if "%CODE%"=="0" exit /b 0
echo %~1: glslc exit code %CODE%
if %CODE% gtr 0 exit /b 1
set /a TRIES+=1
powershell -NoProfile -Command "$o = Get-CimInstance Win32_OperatingSystem; 'free memory {0:n0} MB, free commit {1:n0} of {2:n0} MB' -f ($o.FreePhysicalMemory/1kb), ($o.FreeVirtualMemory/1kb), ($o.TotalVirtualMemorySize/1kb)"
if %TRIES% geq 5 exit /b 1
ping -n 9 127.0.0.1 >nul
goto again
:shaderfail
echo BUILD FAILED: shader did not compile
exit /b 1
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
del obj\selftest.txt obj\flow.log obj\window.log obj\shots1.log obj\shots2.log 2>nul
set "TESTBAD="
echo Testing  %time%
start "" /wait %NAME%.exe --selftest
rem a crash gives a negative code, so anything but 0 counts, and the results have to be there
if not "%errorlevel%"=="0" (echo Self test exit code %errorlevel% & set "TESTBAD=1")
findstr /c:"SELFTEST PASSED" obj\selftest.txt >nul 2>nul || set "TESTBAD=1"
echo Tests done  %time%
if exist obj\memory.log type obj\memory.log
if exist obj\selftest.txt type obj\selftest.txt
if exist obj\flow.log type obj\flow.log
if exist obj\window.log type obj\window.log
rem An empty file called shots.req makes the self test render a tour into shots\ too, without a window
if exist shots.req type obj\shots1.log obj\shots2.log
if defined TESTBAD (echo BUILD FAILED: a test did not pass & exit /b 1)
copy /y %NAME%.exe %NAME%_prebuilt.exe >nul || (echo BUILD FAILED: could not copy %NAME%_prebuilt.exe & exit /b 1)
for %%f in (%NAME%_prebuilt.exe) do echo PREBUILT SIZE %%~zf bytes
if exist shots.req del shots.req
echo BUILD OK
exit /b 0
