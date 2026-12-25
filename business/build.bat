@echo off
rem Makes every GGsoft logo file and picture in brand\ (needs Node and Edge or Chrome).
setlocal
cd /d "%~dp0"
node brand\tools\make.mjs || exit /b 1
echo BUILD OK
exit /b 0
