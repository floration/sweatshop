@echo off
rem Renders the current brand round into rounds\ (needs Node and Edge or Chrome).
setlocal
cd /d "%~dp0"
node tools\make.mjs || exit /b 1
node tools\extra.mjs || exit /b 1
echo BUILD OK
exit /b 0
