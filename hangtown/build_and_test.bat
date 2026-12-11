@echo off
rem Builds, runs the rules and balance tests, then lets the autopilot play in a window. Takes about a minute.
rem Everything it finds goes into test_results.
setlocal
cd /d "%~dp0"
if not exist test_results mkdir test_results
del /q test_results\*.* 2>nul
if exist hangtown.exe del hangtown.exe
call build.bat > test_results\build.txt 2>&1
type test_results\build.txt
if not exist hangtown.exe (echo No hangtown.exe, stopping. & pause & exit /b 1)
echo World, physics and balance tests...
start "" /wait hangtown.exe --selftest --quiet --log test_results\selftest.log
echo Checking Vulkan usage with the validation layer...
start "" /wait hangtown.exe --quiet --windowed --auto --validate --seconds 15 --log test_results\validate.log
echo Measuring speed...
start "" /wait hangtown.exe --quiet --windowed --novsync --size 1920x1080 --auto --threat 8 --seconds 15 --shotevery 900 --shot test_results\run --log test_results\speed.log
findstr /c:"SELFTEST" /c:"FAIL" test_results\selftest.log
findstr /c:"gpu:" /c:"validation layer" /c:"ran " /c:"FATAL" test_results\validate.log test_results\speed.log
echo done> test_results\done.txt
pause
