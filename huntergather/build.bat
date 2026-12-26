@echo off
rem There is no game here yet, only the art style pictures.
rem   styles.req   renders them into styles\ with Blender. Holds "draft" or "final", then the numbers to render.
setlocal
cd /d "%~dp0"
if not exist obj mkdir obj
if not exist styles.req (echo Nothing to do: no styles.req & exit /b 0)
set "BL=C:\Program Files\Blender Foundation\Blender 5.3\blender.exe"
if not exist "%BL%" (echo BUILD FAILED: Blender not found & exit /b 1)
set /p ARGS=<styles.req
del styles.req
rem lowest priority and 10 of the 20 threads, people use this PC
start "" /b /wait /low /affinity 3FF "%BL%" -b --python-exit-code 1 -P tools\styles.py -- %ARGS% > obj\styles.log 2>&1
if errorlevel 1 (
  findstr /v /c:"Fra:" obj\styles.log
  echo BUILD FAILED: styles
  exit /b 1
)
findstr /c:"STYLE" /c:"flock" /c:"Warning" obj\styles.log
echo BUILD OK
