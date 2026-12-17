@echo off
rem Builds ggdesk.exe with whatever C++ compiler this PC has. Visual Studio (or its Build Tools) first, then g++.
setlocal
cd /d "%~dp0"
rem The text font (goochie's MS Sans Serif, from uploads\) is baked into the exe as the byte list src\font_mssans.inc
if not exist assets mkdir assets
if exist assets\determination.ttf del /q assets\determination.ttf
if exist src\font_determination.inc del /q src\font_determination.inc
if not exist assets\ms_sans_serif.ttf if exist uploads\MS_Sans_Serif.ttf copy /y uploads\MS_Sans_Serif.ttf assets\ms_sans_serif.ttf >nul
if exist assets\ms_sans_serif.ttf if not exist src\font_mssans.inc powershell -NoProfile -Command "$b=[IO.File]::ReadAllBytes('assets\ms_sans_serif.ttf'); $s=New-Object Text.StringBuilder; for($i=0;$i -lt $b.Length;$i++){ [void]$s.Append($b[$i]).Append(','); if($i %% 32 -eq 31){ [void]$s.Append([char]10) } }; [IO.File]::WriteAllText('src\font_mssans.inc', $s.ToString())"
if not exist src\font_mssans.inc echo 0, > src\font_mssans.inc
where cl >nul 2>nul && goto msvc
set "VSI=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
if not exist "%VSI%\vswhere.exe" goto gcc
set "VS="
for /f "usebackq delims=" %%i in (`"%VSI%\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS goto gcc
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
where cl >nul 2>nul || goto gcc
:msvc
echo Building with Visual C++
if not exist obj mkdir obj
if exist ggdesk.exe del /q ggdesk.exe
cl /nologo /std:c++17 /O2 /MT /EHsc /W3 /utf-8 /wd4244 /wd4267 /wd4996 /D_CRT_SECURE_NO_WARNINGS /Isrc /Foobj\ /Feggdesk.exe src\main.cpp /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib shell32.lib ole32.lib advapi32.lib comdlg32.lib || (echo BUILD FAILED & exit /b 1)
if not exist ggdesk.exe (echo BUILD FAILED: no ggdesk.exe & exit /b 1)
goto done
:gcc
where g++ >nul 2>nul || goto none
echo Building with g++
if exist ggdesk.exe del /q ggdesk.exe
g++ -std=c++17 -O2 -static -mwindows -municode -Isrc -o ggdesk.exe src/main.cpp -lgdi32 -luser32 -lshell32 -lole32 -ladvapi32 -lcomdlg32 -luuid || (echo BUILD FAILED & exit /b 1)
if not exist ggdesk.exe (echo BUILD FAILED: no ggdesk.exe & exit /b 1)
goto done
:none
echo No C++ compiler found. Install "Desktop development with C++" from the Visual Studio Build Tools.
exit /b 1
:done
copy /y ggdesk.exe ggdesk_prebuilt.exe >nul || (echo BUILD FAILED: could not copy ggdesk_prebuilt.exe & exit /b 1)
echo BUILD OK
exit /b 0
