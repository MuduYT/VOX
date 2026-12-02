@echo off
title Install VoxCraft Plugins (Pitch Pro + Apex Vocal Suite + Vox76-660) for FL Studio
echo ====================================================================
echo   VoxCraft Audio - VST3 Installer fuer FL Studio
echo   Installiert:
echo     1. VoxCraft Pitch Pro.vst3         (Real-Time Pitch, Formant & Throat)
echo     2. VoxCraft Apex Vocal Suite.vst3  (All-in-One Vocal Flaggschiff!)
echo     3. Vox76-660 Master Strip.vst3     (Kompakter Rack-Strip)
echo ====================================================================
echo.

net session >nul 2>&1
if %errorLevel% neq 0 (
    echo Starte mit Administratorrechten fuer C:\Program Files\Common Files\VST3 ...
    powershell -Command "Start-Process '%~f0' -Verb RunAs"
    exit /b
)

set "SRC1=%~dp0Release_VST3\VoxCraft Pitch Pro.vst3"
set "DST1=C:\Program Files\Common Files\VST3\VoxCraft Pitch Pro.vst3"

set "SRC2=%~dp0Release_VST3\VoxCraft Apex Vocal Suite.vst3"
set "DST2=C:\Program Files\Common Files\VST3\VoxCraft Apex Vocal Suite.vst3"

set "SRC3=%~dp0Release_VST3\Vox76-660 Master Strip.vst3"
set "DST3=C:\Program Files\Common Files\VST3\Vox76-660 Master Strip.vst3"

if exist "%SRC1%" (
    echo Kopiere VoxCraft Pitch Pro.vst3 ...
    xcopy /E /I /Y "%SRC1%" "%DST1%" >nul
)

if exist "%SRC2%" (
    echo Kopiere VoxCraft Apex Vocal Suite.vst3 ...
    xcopy /E /I /Y "%SRC2%" "%DST2%" >nul
)

if exist "%SRC3%" (
    echo Kopiere Vox76-660 Master Strip.vst3 ...
    xcopy /E /I /Y "%SRC3%" "%DST3%" >nul
)

echo.
echo [ERFOLG] Alle 3 VST3-Plugins wurden in C:\Program Files\Common Files\VST3 installiert!
echo Oeffne jetzt FL Studio -^> Options -^> Manage plugins -^> Find installed plugins.
echo.
pause
