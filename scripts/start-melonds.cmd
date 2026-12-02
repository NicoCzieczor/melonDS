@echo off
rem Startet den selbst gebauten melonDS mit den DLLs aus MSYS2 UCRT64.
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
start "" "%~dp0..\build\melonDS.exe" %*
