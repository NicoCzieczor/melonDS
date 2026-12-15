#!/usr/bin/env bash
# PokéHub Emu – kopiert nuzlocke-core in den Android-Fork (Entscheidung Phase 6, CLAUDE.md Abschnitt 7).
# Bearbeitet wird NUR hier im Desktop-Fork. Die Kopie im Android-Fork wird jedes Mal komplett ersetzt.
#
# Aufruf (aus Git Bash, im Desktop-Fork):  scripts/sync-core-android.sh [ziel]
# Standard-Ziel: ../melonDS-android/app/src/main/cpp/nuzlocke
set -euo pipefail

FORK="$(cd "$(dirname "$0")/.." && pwd)"
SRC="$FORK/src/nuzlocke"
DEST="${1:-$FORK/../melonDS-android/app/src/main/cpp/nuzlocke}"

# Sicherheitsnetz fürs Löschen: Ziel muss .../nuzlocke heißen und in einem cpp-Ordner liegen
case "$DEST" in
    */cpp/nuzlocke) ;;
    *) echo "Ziel muss auf /cpp/nuzlocke enden: $DEST" >&2; exit 1 ;;
esac
if [ ! -d "$(dirname "$DEST")" ]; then
    echo "Android-Fork nicht gefunden: $(dirname "$DEST")" >&2
    exit 1
fi

rm -rf "$DEST"
mkdir -p "$DEST"
cp -r "$SRC/CMakeLists.txt" "$SRC/core" "$SRC/third_party" "$SRC/data" "$DEST/"

STAND="$(git -C "$FORK" log -1 --format='%h vom %ad' --date=short)"
if [ -n "$(git -C "$FORK" status --porcelain -- src/nuzlocke)" ]; then
    STAND="$STAND + lokale, noch nicht committete Änderungen"
fi

cat > "$DEST/KOPIE-NICHT-BEARBEITEN.txt" <<EOF
Kopie von src/nuzlocke aus dem Desktop-Fork NicoCzieczor/melonDS (nuzlocke-core, GPL-3.0).
Stand: $STAND

NICHT hier bearbeiten. Änderungen im Desktop-Fork machen und dort
    scripts/sync-core-android.sh
ausführen – das ersetzt diesen Ordner komplett.

data/*-original.json werden von app/build.gradle.kts als Assets in die App gepackt.
EOF

echo "Kern kopiert nach $DEST"
echo "Stand: $STAND"
