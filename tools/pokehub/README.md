# PokéHub-Werkzeuge

## `gen-data-pt.mjs` – Platin-Originaldaten erzeugen

Erzeugt `src/nuzlocke/data/pt-original.json` (eingebaut in die App, offline). Nur nötig, wenn sich die Quellen ändern –
die fertige Datei liegt im Repo.

**Quellen vorbereiten** (einmalig, in einen Cache-Ordner außerhalb des Repos, z. B. `C:\dev\pokehub\cache`):

```bash
cd /c/dev/pokehub/cache

# pret/pokeplatinum – nur die benötigten JSON-Dateien (Teil-Klon, wenige MB)
git clone --depth 1 --filter=blob:none --no-checkout https://github.com/pret/pokeplatinum.git
cd pokeplatinum
git sparse-checkout init --no-cone
cat > .git/info/sparse-checkout <<'EOF'
/res/pokemon/*/data.json
/res/pokemon/*/forms/*/data.json
/res/pokemon/move_tutors.json
/res/pokemon/.shared/exp_tables.csv
/res/moves/*/data.json
/res/items/data/tm*.json
/res/items/data/hm*.json
/generated/*.txt
EOF
git checkout main
cd ..

# PokeAPI-CSV-Tabellen
mkdir -p pokeapi && cd pokeapi
for f in pokemon pokemon_forms pokemon_form_names pokemon_types pokemon_form_types types moves abilities move_flavor_text ability_flavor_text egg_group_prose growth_rate_prose; do
  curl -sfL -o $f.csv "https://raw.githubusercontent.com/PokeAPI/pokeapi/master/data/v2/csv/$f.csv"
done
```

**Erzeugen** (aus dem Repo-Ordner, Node 18+):

```bash
node tools/pokehub/gen-data-pt.mjs --pret ../cache/pokeplatinum --pokeapi ../cache/pokeapi \
     --hub /c/Users/Cziec/Dateien/PokemonHub-PWA
```

Das Skript vergleicht Werte, Typen und Attacken mit `SaveViewer/data-pt.js` aus dem Hub und meldet Abweichungen.
Bekannte, geprüfte Abweichungen (pret = Platin gewinnt) stehen in `KNOWN_DIFF` im Skript.

## `gen-data-b2w2.mjs` – Originaldaten Schwarz 2 / Weiß 2 erzeugen

Erzeugt `src/nuzlocke/data/b2w2-original.json` (eine Datei für beide Editionen; die App lädt sie mit der Edition des
Spiels und behält nur deren wilde Pokémon). Quellen: fuddlesworth/pokebw2 (Quellcode-Nachbau von S2/W2) für alle Werte,
die **deutsche Weiß-2-ROM** (nur lokal, nie ins Repo) für deutsche Namen und Beschreibungen, PokeAPI-CSV für
Schlüssel und Formen, Hub für Level-Caps und Typentabelle, `pt-original.json` für Tabellen, die in Gen 4 und 5 gleich
sind (Eigruppen, Wachstum, EP). `maps` = alle 615 Zonen (Nummer wie im Spiel, `loc` = Ort wie im Fangort-Feld) – für
den Ort, an dem der Spieler steht bzw. gestorben ist (S2/W2 Phase 5). `fights` = Story-Kämpfe der Run-Seite (S2/W2 Phase 6):
Auswahl und Reihenfolge stehen von Hand in `STORY` im Skript, alles andere (Ort, Orden, Höchstlevel, Varianten je
Starter/Schwierigkeit, Namen) kommt aus den pokebw2-Skripten, Trainerdaten und der ROM. Bereits vorhandener Klon:
`/res/field/scripts/*.s` in `.git/info/sparse-checkout` ergänzen, dann `git sparse-checkout reapply`.

```bash
cd /c/dev/pokehub/cache
git clone --depth 1 --filter=blob:none --no-checkout https://github.com/fuddlesworth/pokebw2.git
cd pokebw2
git sparse-checkout init --no-cone
cat > .git/info/sparse-checkout <<'EOF'
/res/pokemon/*/data.json
/res/pokemon/*/form_*.json
/res/pokemon/*.json
/res/moves/*/data.json
/res/abilities/*.json
/res/items/*/data.json
/res/types/*.json
/res/natures/*.json
/res/field/encounters/*.json
/res/field/zones/*.json
/res/field/places/*.json
/res/trainers/data/*.json
/res/trainers/classes/*.json
/res/field/scripts/*.s
/src/pml/pml_item.c
/src/pml/pml_met_data.c
/include/pml/pml_met_data.h
/generated/*.txt
EOF
git checkout main
cd /c/dev/pokehub/melonDS
node tools/pokehub/gen-data-b2w2.mjs --pokebw2 ../cache/pokebw2 --pokeapi ../cache/pokeapi \
     --hub /c/Users/Cziec/Dateien/PokemonHub-PWA --rom ../testspiel/w2/Weiss2-DE.nds
```

Gegenproben im Skript: deutsche Pokémon-Namen pokebw2 ↔ ROM, Basiswerte/Typen 1–493 gleich wie Platin, Formen gegen
PokeAPI. Danach `build/nuzlocke_check.exe src/nuzlocke/data/b2w2-original.json b2w2-test`. Eine Edition einzeln
ansehen: `nuzlocke_check "src/nuzlocke/data/b2w2-original.json#white2" view speciesDetail '{"id":572,"form":-1}'`.

## `gen-data-oras.mjs` – Originaldaten Omega Rubin / Alpha Saphir erzeugen

Erzeugt `src/nuzlocke/data/oras-original.json` (eine Datei für beide Editionen). Es gibt keinen ORAS-Decomp, deshalb:
**PKHeX** (`personal_ao` für Basiswerte, Typen, Fähigkeiten, Wachstum, Formen-Werte; `evos_g6.pkl` für Entwicklungen),
**Hub `SaveViewer/data-oras.js`** für alle Namen wie im Spiel (aus einer ORAS-ROM gezogen – PKHeX hat die Namen der
neuesten Spiele, z. B. „Klaps“ statt „Pfund“) und Formnamen, **PokeAPI-CSV** für Schlüssel, Attacken-Werte (Änderungen
nach ORAS über `move_changelog` zurückgedreht) und Formen-Schlüssel, **Hub `DamageCalc/mechanics.js`** für die
Typentabelle, `pt-original.json` für EP-Tabellen. Bisher nur, was Kern und Run brauchen (keine Learnsets, wilden
Pokémon, Zonen, Level-Caps, Story-Kämpfe).

```bash
cd /c/dev/pokehub/cache/pokeapi
for f in move_changelog items item_game_indices pokemon_forms; do
  curl -sfL -o $f.csv "https://raw.githubusercontent.com/PokeAPI/pokeapi/master/data/v2/csv/$f.csv"
done
cd /c/dev/pokehub/melonDS
node tools/pokehub/gen-data-oras.mjs --pkhex ../cache/pkhex --pokeapi ../cache/pokeapi --hub /c/Users/Cziec/Dateien/PokemonHub-PWA
```

Der PKHeX-Klon braucht keinen Checkout (Dateien per `git show HEAD:…`). Gegenproben im Skript: Basiswerte gegen Hub
(müssen 0 Abweichungen haben), Namen/Werte/Entwicklungen gegen S2/W2 (bekannte Gen-6-Änderungen), Formen-Reihenfolge
gegen den Hub. Danach `build/nuzlocke_check.exe src/nuzlocke/data/oras-original.json save6-test
../testspiel/oras/OR-nach-arena2-2026-12-11.main`.

## `check-save5.mjs` + `pkhex-dump/` – S2/W2- und ORAS-Spielstand gegen PKHeX prüfen

Referenz ist PKHeX selbst: `pkhex-dump/` ist ein kleines C#-Programm mit dem NuGet-Paket PKHeX.Core (GPL-3.0 wie
wir). Es liest eine Schwarz-2-/Weiß-2-.sav oder eine ORAS-„main“ (Gen 6, ORAS Phase 3) und schreibt dieselben Felder als JSON
wie `nuzlocke_check … sav`; `check-save5.mjs` vergleicht beides Feld für Feld (Trainer, Team, 24 Boxen, Boxnamen,
Pension). Mit `--random N` füllt PKHeX die Vorlage mit Zufalls-Pokémon (alle Felder, Formen, Eier, Shinys, Namen mit
♂/♀ und Umlauten), speichert mit gültigen Prüfsummen und liest neu – unser Kern liest dieselbe Datei.

.NET 10 SDK muss nicht installiert sein – ein Ordner im Cache reicht (einmalig, ≈ 250 MB):

```bash
cd /c/dev/pokehub/cache
curl -sSL -o dotnet-install.ps1 https://dot.net/v1/dotnet-install.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File dotnet-install.ps1 -Channel 10.0 -InstallDir 'C:\dev\pokehub\cache\dotnet' -NoPath
```

Prüfen (aus dem Repo-Ordner, nach dem Bauen von `nuzlocke_check`; `pkhex-dump` baut sich beim ersten Aufruf selbst
nach `C:/dev/pokehub/cache/pkhex-dump-bin`, andere Orte über `DOTNET=…` und `PKHEX_DUMP_DIR=…`):

```bash
node tools/pokehub/check-save5.mjs ../testspiel/w2/W2-Run-main.sav
node tools/pokehub/check-save5.mjs --random 20 ../testspiel/w2/W2-Run-main.sav
node tools/pokehub/check-save5.mjs ../testspiel/oras/OR-nach-arena2-2026-12-11.main
node tools/pokehub/check-save5.mjs --random 20 ../testspiel/oras/OR-nach-arena2-2026-12-11.main
```

Dazu der Unit-Test ohne PKHeX (Blockwahl Haupt-/Sicherungskopie, kaputte Blöcke, Texte, Verschlüsseln 220 Byte):
`build/nuzlocke_check.exe src/nuzlocke/data/b2w2-original.json save5-test ../testspiel/w2/W2-Run-main.sav`.

## `duo-partner.mjs` – Duo-Testpartner (echter Client gegen Supabase)

Lässt den Duo-Client aus `core/duo_client` (über `nuzlocke_check … duo-pipe`) echt gegen das Supabase des Hubs laufen.
Node macht nur HTTP und WebSocket, das Protokoll ist derselbe C++-Code wie in den Apps. Gedacht als zweiter Spieler,
wenn die App getestet wird und kein zweites Gerät da ist. Aus dem Repo-Ordner, nach dem Bauen von `nuzlocke_check`,
Node 22+ (eingebautes `WebSocket`), aus Git Bash oder PowerShell (das Skript ergänzt `C:\msys64\ucrt64\bin` im PATH):

```bash
# Spieler 1: neue Session, zeigt den Code
node tools/pokehub/duo-partner.mjs --create --sav ../testspiel/Platin-Random-2026-10-27-0054.sav
# Spieler 2: beitreten (ABC123 = angezeigter Code) und einen Kampf spielen (Team-Platz 1 verliert alle 2 s KP)
node tools/pokehub/duo-partner.mjs --join ABC123 --sav ../testspiel/sicherung-56h-champ.sav --battle
```

Weitere Optionen: `--store <datei.json>` (Anmeldung + Session merken, mit nur `--store` fortsetzen), `--seconds <n>`
und `--leave` (nach n Sekunden verlassen), `--other` (als Trainer „Testpartner“ auftreten – nötig für Soul-Link-Paare,
wenn App und Testpartner denselben Spielstand benutzen, sonst haben beide Seiten dieselben Schlüssel). Während es
läuft (Platz 1–6 im Team): `hit <platz> <schaden>`, `hp <platz> <kp>`, `faint <platz>`, `heal`, `dead <platz>` (tot),
`box <platz>` (in die Box), `release <platz>` (freilassen), `shiny <platz>`, `revive <platz>` (Tod zurücknehmen),
`leave`, `quit`. Wie die App stirbt ein verknüpftes Pokémon automatisch mit, wenn es beim Partner stirbt
(Soul Link, „Tod = Tod“), und lebt wieder mit, wenn der Partner den Tod zurücknimmt.
Jeder Start ohne `--store` legt einen neuen anonymen Supabase-Nutzer an.
Die Session-Zeile bleibt nach dem Verlassen in der Datenbank (wird nach 180 Tagen ohne Änderung aufgeräumt).

Ohne Netz geprüft wird derselbe Client mit `nuzlocke_check <daten.json> duoclient-test` (nachgebauter Server).

## `gen-icon.mjs` – App-Symbol erzeugen

Eine Quelle für das Symbol (Entwurf „7 Spielkarte“, 13.12.2026: DS-Modul mit Hub-Ball, Neon-Linien im Verlauf des
Hub-Logos mit Leuchten auf dunklem Blau). Maße und Farben stehen oben im Skript – dort ändern, nie die erzeugten Dateien.

```bash
node tools/pokehub/gen-icon.mjs --android ../melonDS-android
node tools/pokehub/gen-icon.mjs --preview <ordner>     # nur ansehen, schreibt nichts ins Repo
```

- Windows: `src/nuzlocke/desktop/icons/app/` – `pokehub-emu.svg` (Vorlage), `pokehub-emu.ico` (über
  `res/melon.rc.in` in der `.exe`), `app-*.png` (Fenster-Symbol, `PokeHub.cpp`; 384 = Startbild). Bis 24 px nur Modul
  + Ball, bis 48 px dickere Linien, sonst verschwimmen sie. CMake merkt eine neue `.ico` nicht → vor dem Bauen
  `build/src/frontend/qt_sdl/CMakeFiles/melonDS.dir/__/__/__/res/melon.rc.obj` löschen.
- Android (nur mit `--android`): `drawable/pokehub_launcher_{background,monochrome}.xml` (Vektoren),
  `mipmap-*/pokehub_launcher_foreground.png` (Vordergrund als Bild – Vektoren können kein Leuchten),
  `mipmap-anydpi-v26/pokehub_launcher.xml` (adaptives Symbol), `mipmap-*/pokehub_launcher.png` (rund, Android 7).
  Der Entwurf wird so verkleinert, dass die Ecke des Moduls im sicheren Kreis (r 33 dp) bleibt.
- Braucht `rsvg-convert` aus MSYS2 (`C:\msys64\ucrt64\bin`).
