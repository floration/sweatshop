@echo off
rem Builds, runs the rules tests, then plays two short matches by itself in a window. Takes about a minute.
rem Everything it finds goes into test_results.
setlocal
cd /d "%~dp0"
if not exist test_results mkdir test_results
del /q test_results\*.* 2>nul
if exist murk.exe del murk.exe
call build.bat > test_results\build.txt 2>&1
type test_results\build.txt
if not exist murk.exe (echo No murk.exe, stopping. & pause & exit /b 1)
echo Rules, ballistics and network tests...
start "" /wait murk.exe --selftest --quiet --log test_results\selftest.log
echo Checking Vulkan usage with the validation layer...
start "" /wait murk.exe --quiet --windowed --solo --auto --bots 15 --validate --seconds 15 --log test_results\validate.log
echo Measuring speed...
start "" /wait murk.exe --quiet --windowed --novsync --size 1920x1080 --solo --auto --bots 15 --seconds 15 --log test_results\speed.log
echo Screenshots...
start "" /wait murk.exe --quiet --windowed --mute --stage 1 --frames 22 --dt 0.033 --shotevery 20 --shot test_results\close --log test_results\s1.log
start "" /wait murk.exe --quiet --windowed --mute --stage 5 --scope --frames 32 --dt 0.033 --shotevery 30 --shot test_results\thermal --log test_results\s2.log
findstr /c:"SELFTEST" /c:"FAIL" test_results\selftest.log
findstr /c:"gpu:" /c:"validation layer" /c:"ran " /c:"FATAL" test_results\validate.log test_results\speed.log
echo done> test_results\done.txt
pause
