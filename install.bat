@echo off
setlocal
cd /d "%~dp0" || goto :error

set "DEST=%CommonProgramFiles%\VST3"
set "PLUGIN=Concertina.vst3"

if not exist "%PLUGIN%\Contents\" (
    echo ERROR: Concertina.vst3 bundle not found.
    pause
    exit /b 1
)

if not exist "%DEST%" (
    mkdir "%DEST%" || goto :error
)

if exist "%DEST%\%PLUGIN%" (
    echo Removing previous installation...
    rmdir /s /q "%DEST%\%PLUGIN%" || goto :error
)

echo Installing Concertina...
xcopy "%PLUGIN%" "%DEST%\%PLUGIN%\" /E /I /H /Y >nul
if errorlevel 1 goto :error

echo.
echo Done! Restart your DAW and scan for new plugins.
pause
exit /b 0

:error
echo.
echo Installation failed.
echo Close your DAW and run this script as administrator.
pause
exit /b 1
