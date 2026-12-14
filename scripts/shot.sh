#!/usr/bin/env bash
# Startet PokeHubEmu kurz, speichert ein Bild der PokéHub-Oberfläche und beendet das Programm wieder.
# Nutzung (aus dem Repo-Ordner): scripts/shot.sh <ziel.png> [seite] [props-json] [scroll]
#   z. B. scripts/shot.sh /tmp/typen.png types '{"atk":9,"def1":11,"def2":3}' 400
# Optional davor gesetzt:
#   SHOT_ROM=<Datei.nds>        mit diesem Spiel starten (nur Kopien aus testspiel/ benutzen – melonDS schreibt die .sav daneben)
#   SHOT_SOURCE=original|rom    Datenquelle wie mit dem Schalter auf der Startseite
#   SHOT_CLICKS="x,y@ms;…"      Mausklicks ins PokéHub-Fenster (ms nach dem Start der Seite), z. B. Kachel antippen
#   SHOT_DELAY=ms               Foto erst nach so vielen ms (Standard 2000)
#   SHOT_RUN=<run.json>         Run aus einer Datei zeigen (Titelbild hat keinen) – z. B. für die Seite „Begegnungen“
#   SHOT_DUO=<datei.json>       Duo-Vorschau statt echter Verbindung (nuzlocke_check … duo-preview <.sav> <datei.json> …)
#   SHOT_SWITCH=<datei>#<spiel>@<ms>  Spielwechsel nachspielen: ms nach dem Start Daten dieses Spiels laden
#                               (z. B. pt-original.json#platinum@6000) – offene Seiten mit fremdem Pokémon prüfen
#   SHOT_APPDATA=<Ordner>       eigener %APPDATA% (Runs, Duo-Anmeldung/Session) – für Probeläufe, damit nichts in
#                               Nicos echten Dateien landet
# Hinweis: Das Spielfenster blitzt dabei kurz auf.
# Umgebungsvariablen kommen aus Git Bash nicht in MSYS2 an → sie stehen direkt im Befehl.
# Läuft PokeHubEmu schon (z. B. Nico spielt), bricht das Skript ab – es beendet nie fremde Instanzen.
set -u
pids() { tasklist //FI "IMAGENAME eq PokeHubEmu.exe" //FO CSV //NH 2>/dev/null | grep -i pokehubemu | cut -d'"' -f4; }
if [ -n "$(pids)" ]; then
    echo "PokeHubEmu läuft bereits – Abbruch (bitte zuerst schließen)." >&2
    exit 1
fi

target="$1"; page="${2:-}"; props="${3:-}"; scroll="${4:-0}"
rm -f "$target"
wtarget="$(cygpath -w "$(realpath -m "$target")")"
vars="POKEHUB_SHOT='$wtarget' POKEHUB_SHOT_PAGE='$page' POKEHUB_SHOT_PROPS='$props' POKEHUB_SHOT_SCROLL='$scroll'"
[ -n "${SHOT_SOURCE:-}" ] && vars="$vars POKEHUB_SHOT_SOURCE='$SHOT_SOURCE'"
[ -n "${SHOT_CLICKS:-}" ] && vars="$vars POKEHUB_SHOT_CLICKS='$SHOT_CLICKS'"
[ -n "${SHOT_DELAY:-}" ] && vars="$vars POKEHUB_SHOT_DELAY='$SHOT_DELAY'"
[ -n "${SHOT_RUN:-}" ] && vars="$vars POKEHUB_SHOT_RUN='$(cygpath -w "$(realpath "$SHOT_RUN")")'"
[ -n "${SHOT_SWITCH:-}" ] && vars="$vars POKEHUB_SHOT_SWITCH='$SHOT_SWITCH'"
[ -n "${SHOT_DUO:-}" ] && vars="$vars POKEHUB_SHOT_DUO='$(cygpath -w "$(realpath "$SHOT_DUO")")'"
if [ -n "${SHOT_APPDATA:-}" ]; then
    mkdir -p "$SHOT_APPDATA"
    vars="$vars APPDATA='$(cygpath -w "$(realpath "$SHOT_APPDATA")")'"
fi
rom=""
[ -n "${SHOT_ROM:-}" ] && rom="'$(cygpath -w "$(realpath "$SHOT_ROM")")'"
# Altes Log weg – sonst findet die Warteschleife „Bildschirmfoto“ vom letzten Lauf und beendet die App zu früh
rm -f build/pokehub.log
MSYSTEM=UCRT64 /c/msys64/usr/bin/bash.exe -lc "cd \"\$(cygpath -u '$(pwd -W)')\" && $vars ./build/PokeHubEmu.exe $rom" > /dev/null 2>&1 &
for _ in $(seq 1 25); do
    ping -n 2 127.0.0.1 > /dev/null
    grep -q "Bildschirmfoto" build/pokehub.log 2> /dev/null && break
done
# nur die selbst gestartete Instanz beenden (vorher lief keine – siehe oben)
for pid in $(pids); do taskkill //PID "$pid" //F > /dev/null 2>&1; done
grep -E "QML|Bildschirmfoto|Oberfläche|Spieldaten|ROM|Geladenes|Datenquelle|Duo|Run-Dateien" build/pokehub.log
