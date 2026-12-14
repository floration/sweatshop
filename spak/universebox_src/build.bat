@echo off
rem Configure + build UniverseBox with the Visual Studio generator.
rem Needs: Visual Studio 2022 (Desktop C++), CMake 3.20+, Vulkan SDK (VULKAN_SDK set by its installer).
setlocal
if "%VULKAN_SDK%"=="" (
  echo VULKAN_SDK is not set. Install the LunarG Vulkan SDK and open a new terminal.
  exit /b 1
)
cmake -S "%~dp0." -B "%~dp0build" -G "Visual Studio 17 2022" -A x64 || exit /b 1
cmake --build "%~dp0build" --config Release --parallel || exit /b 1
echo.
echo Built: build\Release\ubx_viewer.exe, ubx_bake.exe, ubx_gpubake.exe
echo Try:   build\Release\ubx_viewer.exe scenes\earth_night.ubx
