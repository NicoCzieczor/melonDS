@echo off
rem Startet PokeHub Emu fuer Tests: eigene Run-Dateien und Duo-Session in local\appdata (nicht in Git),
rem damit Testspiel-Laeufe (gleicher Trainer wie der echte Run) nichts in %APPDATA%\PokeHubEmu veraendern.
set "APPDATA=%~dp0..\local\appdata"
if not exist "%APPDATA%" mkdir "%APPDATA%"
call "%~dp0start-pokehub.cmd" %*
