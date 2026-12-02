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
