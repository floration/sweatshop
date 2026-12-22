@echo off
rem Folds src\ into index.html and runs the checks. The game itself needs no build: open index.html.
rem "build.bat fonts" puts every font from uploads\ in the dev panel, not just the one in use.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\build.ps1" %*
if errorlevel 1 (
  echo BUILD FAILED
  exit /b 1
)
