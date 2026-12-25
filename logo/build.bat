@echo off
rem Renders the current brand round into rounds\ (needs Node and Edge or Chrome).
setlocal
cd /d "%~dp0"
node tools\make.mjs || exit /b 1
node tools\extra.mjs || exit /b 1
rem The video needs ffmpeg and is only made again when its script changes.
node tools\intro.mjs || exit /b 1
node tools\intro-clean.mjs || exit /b 1
node tools\worst.mjs || exit /b 1
echo BUILD OK
exit /b 0
