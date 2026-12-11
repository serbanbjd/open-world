@echo off
rem Builds the editor target on Windows. Needs Visual Studio 2022 and Unreal Engine 5.8 (or set UE_ROOT).
if "%UE_ROOT%"=="" set "UE_ROOT=C:\Program Files\Epic Games\UE_5.8"
call "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" MedievalPOCEditor Win64 Development -Project="%~dp0MedievalPOC.uproject" -WaitMutex
echo Build finished. Open MedievalPOC.uproject and press Play.
