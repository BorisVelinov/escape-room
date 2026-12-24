@echo off
rem Starts the prototype fullscreen. Needs Unreal Engine 5.9 and a compiled project, see docs/SETUP.md.
start "" "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0Nerey\Nerey.uproject" -game -fullscreen
