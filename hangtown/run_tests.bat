@echo off
rem Runs the self-test's six independent parts side by side and prints the results. No window opens. Needs hangtown.exe.
setlocal
cd /d "%~dp0"
if not exist test_results mkdir test_results
powershell -NoProfile -Command "$p = 1..6 | ForEach-Object { Start-Process -FilePath '.\hangtown.exe' -ArgumentList '--selftest','--quiet','--part',$_,'--log',('test_results\part' + $_ + '.log') -PassThru }; $p | ForEach-Object { $null = $_.Handle }; $p | Wait-Process; exit ($p | Where-Object { $_.ExitCode -ne 0 } | Measure-Object).Count"
set "BAD=%errorlevel%"
findstr /b /c:"pass" /c:"FAIL" /c:"SELFTEST" /c:"  l" /c:"  the" /c:"      " test_results\part1.log test_results\part2.log test_results\part3.log test_results\part4.log test_results\part5.log test_results\part6.log
if not "%BAD%"=="0" (echo TESTS FAILED in %BAD% of 6 parts & exit /b 1)
echo TESTS OK
exit /b 0
