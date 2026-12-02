#!/usr/bin/env bash
# Führt einen Befehl in MSYS2 UCRT64 im aktuellen Ordner aus.
# Beispiel: scripts/msys.sh "cmake --build build -j\$(nproc)"
MSYSTEM=UCRT64 CHERE_INVOKING=1 /c/msys64/usr/bin/bash.exe -lc "$*"
