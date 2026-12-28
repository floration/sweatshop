@echo off
rem Makes landlock.patch and compiles it for Linux with ggcrop's Zig, if that is there.
rem When obj\autotest exists: builds the whole server with it and tests it in a VM, see test\vm.sh.
setlocal
cd /d "%~dp0"
if not exist ..\cocainediesel\source echo landlock: no Cocaine Diesel source here& exit /b 0
if not exist obj mkdir obj
set "VM="
if exist obj\autotest set "VM=--vm"
node make.js ..\cocainediesel ..\..\ggcrop\obj\zig\zig.exe %VM% || exit /b 1
if not defined VM exit /b 0
set "IP="
if not exist obj\vm\resolute\vmlinuz for /f %%a in ('powershell -NoProfile -Command "([Net.Dns]::GetHostAddresses('archive.ubuntu.com') | Where-Object AddressFamily -eq InterNetwork)[0].IPAddressToString"') do set "IP=%%a"
start "" /b /wait /low wsl -e sh test/vm.sh %IP%
set RESULT=%errorlevel%
if not %RESULT%==0 node test\crash.js obj\server obj\vm\landlock1.log
exit /b %RESULT%
