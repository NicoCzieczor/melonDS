#!/usr/bin/env bash
# PokéHub Emu: kopiert alle DLLs aus MSYS2 neben build/PokeHubEmu.exe.
# Danach startet die .exe auch ohne start-pokehub.cmd (Doppelklick, an die Taskleiste anheften).
# Neu laufen lassen nach jedem MSYS2-Update (pacman -Syu) – sonst passen die kopierten DLLs nicht mehr zur .exe.
# Aufruf aus dem Fork-Ordner (Git Bash): scripts/deploy-dlls.sh
cd "$(dirname "$0")/.." || exit 1
scripts/msys.sh '
set -e
EXE=build/PokeHubEmu.exe
# Qt: DLLs, Plugins (Plattform, Bilder, TLS …) und die QML-Module, die unsere Seiten importieren
windeployqt6 --qmldir src/nuzlocke/desktop/qml --no-translations --no-system-d3d-compiler --no-opengl-sw "$EXE" >/dev/null
# Qt sucht die QML-Module sonst unter <Qt-Ordner>/../share/qt6/qml (MSYS2-Aufbau) → auf build/qml umbiegen
printf "[Paths]\nPrefix = .\nPlugins = .\nQmlImports = qml\n" > build/qt.conf
# Alles andere aus MSYS2 (SDL2, libarchive, ICU, Compiler-Laufzeit …), auch was die Plugins brauchen – bis nichts mehr fehlt
for round in 1 2 3 4 5; do
  new=0
  for f in $(find build -maxdepth 4 \( -name "*.exe" -o -name "*.dll" \) -newer CMakeLists.txt -o \( -name "*.dll" \)); do
    for dep in $(ldd "$f" 2>/dev/null | awk "/\/ucrt64\// {print \$3}"); do
      name=$(basename "$dep")
      if [ ! -f "build/$name" ]; then cp "$dep" build/; new=$((new+1)); fi
    done
  done
  echo "Runde $round: $new DLLs kopiert"
  [ "$new" = 0 ] && break
done
'
