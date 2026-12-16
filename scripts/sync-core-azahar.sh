#!/usr/bin/env bash
# PokéHub – kopiert nuzlocke-core in den Azahar-Fork (PokéHub 3DS, ORAS). Gleiches Prinzip wie sync-core-android.sh:
# Bearbeitet wird NUR hier im Desktop-Fork, die Kopie im Azahar-Fork wird jedes Mal komplett ersetzt.
#
# Aufruf (aus Git Bash, im Desktop-Fork):  scripts/sync-core-azahar.sh [ziel]
# Standard-Ziel: ../azahar/src/nuzlocke
set -euo pipefail

FORK="$(cd "$(dirname "$0")/.." && pwd)"
SRC="$FORK/src/nuzlocke"
DEST="${1:-$FORK/../azahar/src/nuzlocke}"

# Sicherheitsnetz fürs Löschen: Ziel muss .../src/nuzlocke heißen und neben unserem Azahar-Code liegen
case "$DEST" in
    */src/nuzlocke) ;;
    *) echo "Ziel muss auf /src/nuzlocke enden: $DEST" >&2; exit 1 ;;
esac
if [ ! -d "$(dirname "$DEST")/pokehub3ds" ]; then
    echo "Azahar-Fork nicht gefunden (src/pokehub3ds fehlt): $(dirname "$DEST")" >&2
    exit 1
fi

rm -rf "$DEST"
mkdir -p "$DEST/desktop"
cp -r "$SRC/CMakeLists.txt" "$SRC/core" "$SRC/third_party" "$SRC/data" "$DEST/"
# Emulator-unabhängige QML-Oberfläche (gleiche Seiten für DS und 3DS, über PokeHubHost angebunden)
cp "$SRC/desktop/PokeHubHost.h" \
   "$SRC/desktop/PokeHubPanel.h" "$SRC/desktop/PokeHubPanel.cpp" \
   "$SRC/desktop/PokeHubBridge.h" "$SRC/desktop/PokeHubBridge.cpp" \
   "$SRC/desktop/PokeHubJson.h" "$SRC/desktop/PokeHubJson.cpp" \
   "$SRC/desktop/PokeHubNet.h" "$SRC/desktop/PokeHubNet.cpp" \
   "$SRC/desktop/PokeHubDuo.h" "$SRC/desktop/PokeHubDuo.cpp" \
   "$SRC/desktop/pokehub_ui.qrc" "$DEST/desktop/"
cp -r "$SRC/desktop/qml" "$SRC/desktop/icons" "$DEST/desktop/"

STAND="$(git -C "$FORK" log -1 --format='%h vom %ad' --date=short)"
if [ -n "$(git -C "$FORK" status --porcelain -- src/nuzlocke)" ]; then
    STAND="$STAND + lokale, noch nicht committete Änderungen"
fi

cat > "$DEST/KOPIE-NICHT-BEARBEITEN.txt" <<EOF
Kopie von src/nuzlocke aus dem Desktop-Fork NicoCzieczor/melonDS (nuzlocke-core, GPL-3.0).
Stand: $STAND

NICHT hier bearbeiten. Änderungen im Desktop-Fork machen und dort
    scripts/sync-core-azahar.sh
ausführen – das ersetzt diesen Ordner komplett.

Eingebunden über src/CMakeLists.txt (add_subdirectory), benutzt von src/pokehub3ds.
EOF

echo "Kern kopiert nach $DEST"
echo "Stand: $STAND"
