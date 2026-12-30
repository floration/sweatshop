@echo off
rem Called by build.bat when there is a models.req. Returns 0: go on building, 1: failed, 2: only pictures were wanted.
set "BL=C:\Program Files\Blender Foundation\Blender 5.3\blender.exe"
if not exist "%BL%" (echo BUILD FAILED: Blender not found & exit /b 1)
set /p MARGS=<models.req
del models.req
start "" /b /wait /low /affinity 3FF "%BL%" -b --python-exit-code 1 -P tools\models.py -- %MARGS% > obj\models.log 2>&1
if errorlevel 1 (
  findstr /v /c:"Fra:" obj\models.log
  echo BUILD FAILED: models
  exit /b 1
)
findstr /c:"PACK" obj\models.log
echo %MARGS% | findstr /b "look" >nul && (echo PICTURES ONLY & exit /b 2)
exit /b 0
