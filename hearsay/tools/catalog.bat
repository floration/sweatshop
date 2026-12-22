@echo off
rem Fetches the file lists of the CC0 USC sound effect libraries on archive.org into obj\cat, to pick recordings from.
rem Only needed to look for new recordings; a normal build never runs this.
setlocal enabledelayedexpansion
cd /d "%~dp0.."
if not exist obj\cat mkdir obj\cat
set "ARGS="
for %%i in (SSE_Library_FOOTSTEPS SSE_Library_GUNS SSE_Library_BULLETS SSE_Library_HUMAN SSE_Library_WATER SSE_Library_METAL SSE_Library_GLASS SSE_Library_ROCKS SSE_Library_CLOCKS SSE_Library_MACHINES SSE_Library_MECHANICAL SSE_Library_ELECTRICITY SSE_Library_SWOOSHES SSE_Library_FOLEY SSE_Library_WEAPONS SSE_Library_OBJECTS SSE_Library_MOVEMENT SSE_Library_VOICES SSE_Library_FIGHT SSE_Library_DIRT_SAND SSE_Library_AIR SSE_Library_CERAMICS SSE_Library_ARCHIVED SSE_Library_AMBIENCE SSE_Library_ALARMS SSE_Library_BELLS Red_Library_Footsteps_1 Red_Library_Footsteps_2 Red_Library_Footsteps_3 Red_Library_Footsteps_4 Red_Library_Guns_Misc Red_Library_Metal Red_Library_Water_1 Red_Library_Water_2 Red_Library_Machines_1 Red_Library_Machines_2 Red_Library_Foley_Props_1 Red_Library_Foley_Props_2 Red_Library_Foley_Props_3 Red_Library_Foley_Props_4 Red_Library_Foley_Props_5 Red_Library_Impacts Red_Library_Fights Red_Library_Voices_Men_1 Red_Library_Voices_Men_2 Red_Library_Weapons_Misc Red_Library_Sci-Fi Red_Library_Creaks Red_Library_Tools Red_Library_Crashes) do (
  if not exist "obj\cat\%%i.json" set "ARGS=!ARGS! -o obj\cat\%%i.json https://archive.org/metadata/%%i"
)
if defined ARGS curl -sfL -m 90 -Z --parallel-max 6 !ARGS!
exit /b 0
