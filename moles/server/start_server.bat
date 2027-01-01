@echo off
rem A MOLES Archipelago server on a Windows PC or Windows VPS. Close its window to end it.
rem Settings are explained at the top of src\server.h. UDP port 47620 has to be open.
cd /d "%~dp0"
if exist ..\moles_prebuilt.exe cd ..
start "" moles_prebuilt.exe --server --console %* --kills 20 --bots 3
