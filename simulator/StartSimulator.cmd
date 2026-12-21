@echo off
rem Launch the local Qt debug simulator from any working directory.
rem Override QT_BIN for another Qt installation.
setlocal
if not defined QT_BIN set "QT_BIN=D:\Qt\6.12.1\msvc2022_64\bin"
set "PATH=%QT_BIN%;%PATH%"
set "APP=%~dp0..\build\qt-debug\simulator\RefereeSimulator.exe"
if not exist "%APP%" (
    echo Build the RefereeSimulator target in qt-debug first.
    pause
    exit /b 1
)
start "" "%APP%"
