@echo off
rem Clampire is a single-file browser game (index.html). Nothing to compile.
rem This script runs a headless smoke test with Node.js if it is installed.
setlocal
cd /d "%~dp0"
where node >nul 2>nul
if errorlevel 1 (
  echo Node.js not found - skipping smoke test. Just open index.html in a browser.
  echo BUILD OK
  exit /b 0
)
node tools\smoke.js
if errorlevel 1 (
  echo BUILD FAILED
  exit /b 1
)
echo BUILD OK
