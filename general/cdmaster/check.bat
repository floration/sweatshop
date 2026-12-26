@echo off
rem Tests the master server, builds it for Linux, makes the game's patch and checks that it compiles.
rem Go isn't installed here, so the official zip is unpacked into obj\ once. Nothing is installed.
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj
set GOVER=go1.27.5.windows-amd64.zip
set GOSUM=d32fac0b088b92c35df5c230fd5e8a71f3b68c5196c5c53dd349cbcb989e1847
set GO=go
where go >nul 2>nul && goto havego
set GO=%~dp0obj\go\bin\go.exe
if exist "%GO%" goto havego
echo getting Go
curl.exe -sSfL -o obj\go.zip https://go.dev/dl/%GOVER% || exit /b 1
powershell -NoProfile -Command "if ((Get-FileHash -Algorithm SHA256 'obj\go.zip').Hash -ne '%GOSUM%') { Write-Host 'Go checksum is wrong'; exit 1 }" || exit /b 1
%SystemRoot%\System32\tar.exe -xf obj\go.zip -C obj || exit /b 1
del obj\go.zip
:havego
set GOCACHE=%~dp0obj\cache
set GOPATH=%~dp0obj\path
set GOENV=off
set GOTOOLCHAIN=local
set GOMAXPROCS=6
rem obj holds Go's own source, keep the tools out of it
"%GO%" vet . || exit /b 1
"%GO%" test -count=1 -v . || exit /b 1
set GOOS=linux
set GOARCH=amd64
set CGO_ENABLED=0
"%GO%" build -trimpath -ldflags "-s -w" -o obj\cdmaster . || exit /b 1
echo linux build ok

if not exist ..\cocainediesel\source exit /b 0
node cd\patch.js ..\cocainediesel obj cocainediesel.patch || exit /b 1
set VSW="%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist %VSW% echo no Visual Studio, patch not compiled& exit /b 0
for /f "usebackq delims=" %%i in (`%VSW% -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set VS=%%i
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
set F=/nologo /Zs /std:c++20 /W3 /wd4244 /wd4267 /wd4530 /we4477 /we4715 /D_CRT_SECURE_NO_WARNINGS /GR- /EHs-c- /I obj\b\source /I ..\cocainediesel\source /I ..\cocainediesel\libs
for %%f in (server\sv_master server\sv_oob server\sv_main server\sv_ccmds qcommon\net client\server_browser client\cl_main client\cl_menus) do (
  cl %F% /I ..\cocainediesel\libs\sdl /I ..\cocainediesel\source\client obj\b\source\%%f.cpp || exit /b 1
)
echo patch compiles
exit /b 0
