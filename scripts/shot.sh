#!/usr/bin/env bash
# Startet PokeHubEmu kurz, speichert ein Bild der PokéHub-Oberfläche und beendet das Programm wieder.
# Nutzung (aus dem Repo-Ordner): scripts/shot.sh <ziel.png>
# Hinweis: Das Spielfenster blitzt dabei kurz auf.
set -u
target="$1"
rm -f "$target"
wtarget="$(cygpath -w "$(realpath -m "$target")")"
MSYSTEM=UCRT64 /c/msys64/usr/bin/bash.exe -lc "cd \"\$(cygpath -u '$(pwd -W)')\" && POKEHUB_SHOT='$wtarget' ./build/PokeHubEmu.exe" > /dev/null 2>&1 &
for _ in $(seq 1 20); do
    ping -n 2 127.0.0.1 > /dev/null
    grep -q "Bildschirmfoto" build/pokehub.log 2> /dev/null && break
done
taskkill //IM PokeHubEmu.exe //F > /dev/null 2>&1
grep -E "QML|Bildschirmfoto|Oberfläche" build/pokehub.log
