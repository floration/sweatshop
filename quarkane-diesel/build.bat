@echo off
setlocal
cd /d "%~dp0"
set N=quarkane-diesel
set "X="
if not exist obj mkdir obj
if not exist vkheaders\vulkan\vulkan_core.h if exist ..\hangtown\vkheaders xcopy /e /i /q /y ..\hangtown\vkheaders vkheaders >nul
set L=..\leftovers\cocainediesel\source
if not exist shaders\cd\standard.hlsl if exist %L% xcopy /e /i /q /y %L%\client\renderer\hlsl shaders\cd >nul
if not exist shaders\shader_shared.h if exist %L% copy /y %L%\client\renderer\shader_shared.h shaders\ >nul
if not exist src\ubx\ubx\core\sky.h if exist ..\spak\universebox_src xcopy /e /i /q /y ..\spak\universebox_src\include src\ubx >nul
if not exist src\ubx\config.cpp if exist ..\spak\universebox_src copy /y ..\spak\universebox_src\src\config.cpp src\ubx\ >nul
if not exist src\ubx\README.md if exist ..\spak\universebox_src copy /y ..\spak\universebox_src\README.md src\ubx\ >nul
if not exist GPL.txt if exist %L% copy /y %L%\gnu.txt GPL.txt >nul
if not exist CD_LICENSE.txt if exist %L% copy /y %L%\..\base\license.txt CD_LICENSE.txt >nul
if not exist src\ob.inc if exist %L% findstr /v "LYNCHED EARRAPED" %L%\cgame\obituaries.h >src\ob.inc
if not exist src\mo.inc if exist %L% copy /y %L%\cgame\mini_obituaries.h src\mo.inc >nul
if defined VULKAN_SDK if exist "%VULKAN_SDK%\Bin\glslc.exe" set "X=%VULKAN_SDK%\Bin\glslc.exe"
if not defined X for /d %%d in ("C:\VulkanSDK\*") do if exist "%%d\Bin\glslc.exe" set "X=%%d\Bin\glslc.exe"
if defined X for %%f in (shaders\*.vert shaders\*.frag) do "%X%" --target-env=vulkan1.3 -O -mfmt=c -o src\%%~nxf.inc %%f || (echo BUILD FAILED & exit /b 1)
where cl >nul 2>nul && goto m
set "I=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
if not exist "%I%\vswhere.exe" goto g
set "S="
for /f "usebackq delims=" %%i in (`"%I%\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "S=%%i"
if not defined S goto g
call "%S%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
where cl >nul 2>nul || goto g
:m
set Z=/nologo /std:c++17 /O2 /MT /EHsc /W3 /wd4244 /wd4305 /wd4267 /wd4996 /wd4838 /D_CRT_SECURE_NO_WARNINGS /Foobj\
if exist pack.req del /q src\assets.pak pack.req 2>nul
if not exist src\assets.pak (
  cl %Z% /Feobj\pk.exe src\pk.cpp /link ..\general\cocainediesel\libs\zstd\windows-release\zstd.lib cabinet.lib || (echo BUILD FAILED & exit /b 1)
  obj\pk.exe || (echo BUILD FAILED & exit /b 1)
)
if exist mp.req del /q src\cf.pak mp.req 2>nul
if not exist src\cf.pak (
  cl %Z% /Feobj\mp.exe src\mp.cpp /link ..\general\cocainediesel\libs\zstd\windows-release\zstd.lib cabinet.lib || (echo BUILD FAILED & exit /b 1)
  obj\mp.exe || (echo BUILD FAILED & exit /b 1)
)
if exist gm.req (
  if not exist obj\gg md obj\gg
  if not exist obj\qo.obj cl %Z% /c src\qo.cpp || (echo BUILD FAILED & exit /b 1)
  if not exist obj\gg\ggtex.obj cl %Z% /c /fp:fast /I..\ggmap\src /Foobj\gg\ ..\ggmap\src\ggtex.cpp || (echo BUILD FAILED & exit /b 1)
  cl %Z% /bigobj /utf-8 /I..\ggmap\vkheaders /I..\ggmap\src /Feobj\gm.exe src\gm.cpp obj\qo.obj obj\gg\ggtex.obj /link user32.lib gdi32.lib shell32.lib comdlg32.lib ole32.lib windowscodecs.lib advapi32.lib ws2_32.lib winhttp.lib crypt32.lib || (echo BUILD FAILED & exit /b 1)
  obj\gm.exe
  type obj\gm.log
  del /q gm.req
  echo 1 >mq.req
)
if exist gs.req (
  if not exist obj\gs md obj\gs
  if not exist obj\qo.obj cl %Z% /c src\qo.cpp || (echo BUILD FAILED & exit /b 1)
  cl %Z% /bigobj /GR- /DNOMINMAX /D_WIN32_WINNT=0x0A00 /I..\ggscapes\vkheaders /I..\ggscapes\src /I..\ggscapes\universebox_src\include /Foobj\gs\ /Feobj\gs.exe src\gs.cpp ..\ggscapes\src\ubxsky.cpp ..\ggscapes\src\earth.cpp ..\ggscapes\src\wire.cpp obj\qo.obj /link user32.lib gdi32.lib shell32.lib ole32.lib windowscodecs.lib ws2_32.lib winhttp.lib crypt32.lib || (echo BUILD FAILED & exit /b 1)
  obj\gs.exe
  type obj\gs.log
  del /q gs.req
  echo 1 >mq.req
)
if not exist src\mp.pak echo 1 >mq.req
if exist mq.req (
  if not exist obj\cd02 git clone --depth 1 -b v0.0.2.22 https://github.com/mikejsavage/cocainediesel obj\cd02
  if not exist obj\cd09 git clone --depth 1 -b v0.0.9.53 https://github.com/mikejsavage/cocainediesel obj\cd09
  if not exist obj\cd10 git clone --depth 1 -b v0.1.0.40 https://github.com/mikejsavage/cocainediesel obj\cd10
  cl %Z% /Feobj\mq.exe src\mq.cpp /link ..\general\cocainediesel\libs\zstd\windows-release\zstd.lib cabinet.lib || (echo BUILD FAILED & exit /b 1)
  obj\mq.exe || (echo BUILD FAILED & exit /b 1)
  del /q mq.req
)
if exist cl.req del /q src\cl.pak cl.req 2>nul
if not exist src\cl.pak (
  cl %Z% /Feobj\cl.exe src\cl.cpp /link cabinet.lib || (echo BUILD FAILED & exit /b 1)
  obj\cl.exe || (echo BUILD FAILED & exit /b 1)
)
if exist unit.req del /q obj\k.obj obj\nanohrtf.obj unit.req 2>nul
if exist src\k.cpp if not exist obj\k.obj cl %Z% /c /DNOMINMAX /Isrc\ubx src\k.cpp || (echo BUILD FAILED & exit /b 1)
if not exist obj\nanohrtf.obj cl %Z% /c src\nanohrtf.cpp || (echo BUILD FAILED & exit /b 1)
if not exist obj\d.obj cl %Z% /w /c src\d.cpp || (echo BUILD FAILED & exit /b 1)
rc /nologo /fo obj\r.res src\r.rc >nul || (echo BUILD FAILED & exit /b 1)
call :u %N%.exe
cl %Z% /Ivkheaders /Fe%N%.exe src\main.cpp obj\k.obj obj\nanohrtf.obj obj\d.obj obj\r.res /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib winmm.lib advapi32.lib ws2_32.lib cabinet.lib shell32.lib ole32.lib windowscodecs.lib
goto d
:g
where g++ >nul 2>nul || (echo no compiler & exit /b 1)
call :u %N%.exe
windres src\r.rc -O coff -o obj\r.o || (echo BUILD FAILED & exit /b 1)
g++ -std=c++17 -O2 -static -mwindows -DNOMINMAX -Ivkheaders -Isrc/ubx -o %N%.exe src/main.cpp src/k.cpp src/nanohrtf.cpp src/d.cpp obj/r.o -lwinmm -lgdi32 -luser32 -ladvapi32 -lws2_32 -lcabinet -lshell32 -lole32 -lwindowscodecs -luuid
goto d
:u
if not exist "%~1" exit /b 0
2>nul (>>"%~1" call ) && exit /b 0
move /y "%~1" "obj\%~n1.running%RANDOM%.exe" >nul 2>nul
exit /b 0
:d
if errorlevel 1 (echo BUILD FAILED & exit /b 1)
call :u %N%_prebuilt.exe
copy /y %N%.exe %N%_prebuilt.exe >nul || (echo BUILD FAILED & exit /b 1)
if exist test.req (
  for /f "usebackq delims=" %%n in ("test.req") do (
    start "" /wait /b /low /affinity 3FF %N%.exe --%%n
    if errorlevel 1 echo EXIT %%n
  )
  type obj\test_*.log 2>nul
  del /q obj\test_*.log test.req 2>nul
)
echo BUILD OK
exit /b 0
