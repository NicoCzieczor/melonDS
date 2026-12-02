@echo off
rem Startet PokeHub Emu (eigener melonDS-Build) mit den DLLs aus MSYS2 UCRT64.
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
start "" "%~dp0..\build\PokeHubEmu.exe" %*
