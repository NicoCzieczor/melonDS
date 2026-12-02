#!/usr/bin/env bash
# Startet PokeHubEmu kurz, speichert ein Bild der PokéHub-Oberfläche und beendet das Programm wieder.
# Nutzung (aus dem Repo-Ordner): scripts/shot.sh <ziel.png> [seite] [props-json] [scroll]
#   z. B. scripts/shot.sh /tmp/typen.png types '{"atk":9,"def1":11,"def2":3}' 400
# Hinweis: Das Spielfenster blitzt dabei kurz auf.
# Umgebungsvariablen kommen aus Git Bash nicht in MSYS2 an → sie stehen direkt im Befehl.
set -u
target="$1"; page="${2:-}"; props="${3:-}"; scroll="${4:-0}"
rm -f "$target"
wtarget="$(cygpath -w "$(realpath -m "$target")")"
vars="POKEHUB_SHOT='$wtarget' POKEHUB_SHOT_PAGE='$page' POKEHUB_SHOT_PROPS='$props' POKEHUB_SHOT_SCROLL='$scroll'"
MSYSTEM=UCRT64 /c/msys64/usr/bin/bash.exe -lc "cd \"\$(cygpath -u '$(pwd -W)')\" && $vars ./build/PokeHubEmu.exe" > /dev/null 2>&1 &
for _ in $(seq 1 20); do
    ping -n 2 127.0.0.1 > /dev/null
    grep -q "Bildschirmfoto" build/pokehub.log 2> /dev/null && break
done
taskkill //IM PokeHubEmu.exe //F > /dev/null 2>&1
grep -E "QML|Bildschirmfoto|Oberfläche|Spieldaten" build/pokehub.log
