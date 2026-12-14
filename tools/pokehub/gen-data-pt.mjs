#!/usr/bin/env node
/*
 * PokéHub Emu – erzeugt die eingebauten Platin-Originaldaten (src/nuzlocke/data/pt-original.json).
 * Wird nur von Hand ausgeführt, wenn sich die Quellen ändern; das Ergebnis liegt im Repo, damit Bauen ohne Internet geht.
 *
 * Quellen (nichts davon von Hand abgetippt):
 *  - pret/pokeplatinum (Quellcode-Nachbau von Platin): Basiswerte, Typen, Fähigkeiten, Fangrate, Eigruppen, Wachstum,
 *    Entwicklungen, Learnsets (Level, TM/VM, Tutor, Ei), Attacken (Typ, Klasse, Stärke, Genauigkeit, AP, Priorität,
 *    Effekt), TM-Zuordnung, Kategorie („Samen“), EP-Tabellen, englische Beschreibungen aus Platin.
 *  - Pokémon Hub (Nicos PWA) SaveViewer/data-pt.js: deutsche/englische Namen (Pokémon, Attacken, Fähigkeiten, Items, Typen)
 *    – aus PKHeX, Gen-4-Schreibweise. Dazu DamageCalc/mechanics.js: Gen-4-Typentabelle.
 *  - PokeAPI-CSV: Größe/Gewicht (metrisch), deutsche Formnamen, Eigruppen- und Wachstumsnamen, deutsche Beschreibungen
 *    von Attacken/Fähigkeiten (erst ab X/Y vorhanden – Effekt gleich, Wortlaut neuer), englische Fähigkeiten-Texte (Platin).
 *  Bewusst NICHT übernommen: Pokédex-Einträge (Fließtext aus dem Spiel).
 *
 * Aufruf (Node 18+, aus dem Repo-Ordner):
 *   node tools/pokehub/gen-data-pt.mjs --pret <pokeplatinum> --pokeapi <csv-ordner> --hub <PokemonHub-PWA>
 * Vorbereitung siehe tools/pokehub/README.md.
 */
import fs from 'node:fs';
import path from 'node:path';
import vm from 'node:vm';
import { createRequire } from 'node:module';

const require = createRequire(import.meta.url);

// ── Argumente ────────────────────────────────────────────────────────────────
const args = Object.fromEntries(process.argv.slice(2).reduce((acc, a, i, all) => {
  if (a.startsWith('--')) acc.push([a.slice(2), all[i + 1]]);
  return acc;
}, []));
// (Vorbereitung: zusätzlich pokemon_types, pokemon_form_types, types aus PokeAPI – siehe README)
for (const k of ['pret', 'pokeapi', 'hub']) {
  if (!args[k]) { console.error(`Fehlt: --${k} <ordner>`); process.exit(1); }
}
const PRET = path.resolve(args.pret);
const CSV_DIR = path.resolve(args.pokeapi);
const HUB = path.resolve(args.hub);
const OUT = path.resolve(args.out || 'src/nuzlocke/data/pt-original.json');

const warnings = [];
const warn = (msg) => warnings.push(msg);

// ── Hilfen ───────────────────────────────────────────────────────────────────
const readJson = (file) => JSON.parse(fs.readFileSync(file, 'utf8'));
const lines = (file) => fs.readFileSync(file, 'utf8').split(/\r?\n/).map(s => s.trim()).filter(Boolean);

// CSV mit Anführungszeichen, Kommas und Zeilenumbrüchen in Feldern
function parseCsv(file) {
  const text = fs.readFileSync(file, 'utf8');
  const rows = [];
  let row = [], field = '', quoted = false;
  for (let i = 0; i < text.length; i++) {
    const c = text[i];
    if (quoted) {
      if (c === '"' && text[i + 1] === '"') { field += '"'; i++; }
      else if (c === '"') quoted = false;
      else field += c;
    } else if (c === '"') quoted = true;
    else if (c === ',') { row.push(field); field = ''; }
    else if (c === '\n' || c === '\r') {
      if (c === '\r' && text[i + 1] === '\n') i++;
      row.push(field); field = '';
      if (row.length > 1 || row[0] !== '') rows.push(row);
      row = [];
    } else field += c;
  }
  if (field !== '' || row.length) { row.push(field); rows.push(row); }
  const head = rows.shift();
  return rows.map(r => Object.fromEntries(head.map((h, i) => [h, r[i]])));
}

// Spieltext aufräumen: Zeilenumbrüche, weiche Trennstriche, doppelte Leerzeichen
function cleanText(s) {
  return String(s || '')
    .replace(/­\s*/g, '')        // weicher Trennstrich am Zeilenende → Wort zusammenfügen
    .replace(/-\n(?=[a-zäöü])/g, '')  // harter Trennstrich am Zeilenende vor Kleinbuchstabe
    .replace(/[\n\f\r]+/g, ' ')
    .replace(/\s{2,}/g, ' ')
    .trim();
}

// Konstantenlisten von pret: Zeile n = Nummer n (z. B. SPECIES_BULBASAUR in Zeile 1)
function constList(name, prefix) {
  const list = lines(path.join(PRET, 'generated', name)).filter(l => l.startsWith(prefix)).map(l => l.split(/\s*=\s*/)[0]);
  return { list, id: Object.fromEntries(list.map((k, i) => [k, i])) };
}

// pret generated/vars_flags.txt: Aufzählung wie ein C-enum – jede Zeile = vorige + 1, „X = Y“ setzt auf Y (Zahl oder Name)
function enumList(name) {
  const id = {};
  let n = -1;
  for (const l of lines(path.join(PRET, 'generated', name))) {
    const [k, v] = l.split(/\s*=\s*/);
    if (v === undefined) n++;
    else if (/^(0x[0-9a-f]+|\d+)$/i.test(v)) n = Number(v);
    else if (v in id) n = id[v];
    else { warn(`${name}: ${k} = ${v} – unbekannter Name`); n++; }
    id[k] = n;
  }
  return id;
}

// ── Hub-Daten ────────────────────────────────────────────────────────────────
const ctx = { window: {} };
vm.createContext(ctx);
vm.runInContext(fs.readFileSync(path.join(HUB, 'SaveViewer', 'data-pt.js'), 'utf8'), ctx);
const PT = ctx.window.PT_DATA;
const DMG = require(path.join(HUB, 'DamageCalc', 'mechanics.js'));

// ── Konstanten ───────────────────────────────────────────────────────────────
const SPECIES = constList('species.txt', 'SPECIES_');
const MOVES = constList('moves.txt', 'MOVE_');
const ITEMS = constList('items.txt', 'ITEM_');
const ABILITIES = constList('abilities.txt', 'ABILITY_');
const EGG_GROUPS = constList('egg_groups.txt', 'EGG_GROUP_');
const EXP_RATES = constList('exp_rates.txt', 'EXP_RATE_');
const GENDER = Object.fromEntries(lines(path.join(PRET, 'generated', 'gender_ratios.txt'))
  .map(l => l.split(/\s*=\s*/)).map(([k, v]) => [k, Number(v)]));
// Typ-Nummern im Spiel („???“ = 9 zwischen Stahl und Feuer) – braucht nur die Form-Nummer von Arceus
const PRET_TYPES = constList('pokemon_types.txt', 'TYPE_').list.map(t => t.replace(/^TYPE_/, '').toLowerCase());

// Typen in der Reihenfolge von data-pt.js / PKHeX (ohne Fee – die gibt es in Gen 4 nicht). Dahinter „???“ (Nr. 17):
// in Gen 4 nur der Typ der Attacke Fluch, wirkt gegen nichts besonders.
const TYPE_KEYS = ['normal', 'fighting', 'flying', 'poison', 'ground', 'rock', 'bug', 'ghost', 'steel',
  'fire', 'water', 'grass', 'electric', 'psychic', 'ice', 'dragon', 'dark', 'mystery'];
const typeIndex = (pretType) => {
  const i = TYPE_KEYS.indexOf(pretType.replace(/^TYPE_/, '').toLowerCase());
  if (i < 0) throw new Error('Unbekannter Typ ' + pretType);
  return i;
};
const types = TYPE_KEYS.map((key, i) => key === 'mystery'
  ? { key, de: '???', en: '???' }
  : { key, de: PT.text.de.types[i], en: PT.text.en.types[i] });
const chart4 = DMG.chartFor(4);
const typeChart = TYPE_KEYS.map(atk => TYPE_KEYS.map(def => (chart4[atk] && chart4[atk][def] !== undefined) ? chart4[atk][def] : 1));

// ── PokeAPI ──────────────────────────────────────────────────────────────────
const LANG_DE = '6', LANG_EN = '9', VG_PLATINUM = '9', VG_XY = '15';
const pokeapiPokemon = parseCsv(path.join(CSV_DIR, 'pokemon.csv'));
const pokeapiForms = parseCsv(path.join(CSV_DIR, 'pokemon_forms.csv'));
const formNamesDe = new Map(parseCsv(path.join(CSV_DIR, 'pokemon_form_names.csv'))
  .filter(r => r.local_language_id === LANG_DE).map(r => [r.pokemon_form_id, r.form_name]));
const formNamesEn = new Map(parseCsv(path.join(CSV_DIR, 'pokemon_form_names.csv'))
  .filter(r => r.local_language_id === LANG_EN).map(r => [r.pokemon_form_id, r.form_name]));

function flavor(file, idKey, vg, lang) {
  const m = new Map();
  for (const r of parseCsv(path.join(CSV_DIR, file)))
    if (r.version_group_id === vg && r.language_id === lang && !m.has(r[idKey])) m.set(r[idKey], cleanText(r.flavor_text));
  return m;
}
const moveDescDe = flavor('move_flavor_text.csv', 'move_id', VG_XY, LANG_DE);
const abilityDescDe = flavor('ability_flavor_text.csv', 'ability_id', VG_XY, LANG_DE);
const abilityDescEn = flavor('ability_flavor_text.csv', 'ability_id', VG_PLATINUM, LANG_EN);

const prose = (file, idKey) => new Map(parseCsv(path.join(CSV_DIR, file))
  .filter(r => r.local_language_id === LANG_DE).map(r => [r[idKey], r.name]));
const eggGroupDe = prose('egg_group_prose.csv', 'egg_group_id');
const growthDe = prose('growth_rate_prose.csv', 'growth_rate_id');

// ── TM/VM → Attacke ──────────────────────────────────────────────────────────
const machines = [];
for (const kind of ['tm', 'hm']) {
  for (let n = 1; n <= (kind === 'tm' ? 92 : 8); n++) {
    const name = `${kind.toUpperCase()}${String(n).padStart(2, '0')}`;
    const item = readJson(path.join(PRET, 'res', 'items', 'data', `${kind}${String(n).padStart(2, '0')}.json`));
    machines.push({ name, move: MOVES.id[item.teachesMove] });
  }
}
const machineIndex = Object.fromEntries(machines.map((m, i) => [m.name, i]));

// ── Attacken ─────────────────────────────────────────────────────────────────
const CAT = { CLASS_STATUS: 'status', CLASS_PHYSICAL: 'phys', CLASS_SPECIAL: 'spec' };
const CAT_DATA_PT = { status: 1, phys: 2, spec: 3 };   // Kodierung in data-pt.js moveInfo[4]
// Bekannte, geprüfte Abweichungen zu data-pt.js – pret = Platin gewinnt.
// (Scheinwerfer 295 und Fluch 174 waren in data-pt.js falsch, im Hub korrigiert per SaveViewer/tools/fix-data-pt-gen4.js)
// Schlüssel wie bei PokeAPI/Hub ("self-destruct", "huge-power") – aus den PokeAPI-Tabellen nach Nummer (in Gen 4 gleich).
// pret schreibt manche anders (MOVE_SELFDESTRUCT), deshalb nicht aus den pret-Namen ableiten.
const apiMoveKey = new Map(parseCsv(path.join(CSV_DIR, "moves.csv")).map(r => [Number(r.id), r.identifier]));
const apiAbilityKey = new Map(parseCsv(path.join(CSV_DIR, "abilities.csv")).map(r => [Number(r.id), r.identifier]));
const KNOWN_DIFF = {
  174: 'Fluch: Typ ??? ist hier Nr. 17 (es gibt keine Fee), in data-pt.js Nr. 18 (hinter Fee)',
  386: 'Strafattacke: variable Stärke (60 + 20 je Statuswert-Stufe), data-pt nennt den Grundwert',
};
const moves = [null];
for (let id = 1; id < MOVES.list.length; id++) {
  const key = MOVES.list[id];
  const dir = path.join(PRET, 'res', 'moves', key.replace(/^MOVE_/, '').toLowerCase());
  const d = readJson(path.join(dir, 'data.json'));
  // Stärke 1 bei Schadensattacken = im Spiel „variabel“ (Rückkehr, Fußkick, Dreschflegel …) → 0 + varPower
  const varPower = d.class !== 'CLASS_STATUS' && d.power === 1;
  const move = {
    id,
    key: apiMoveKey.get(id) || key.replace(/^MOVE_/, "").toLowerCase(),   // wie PokeAPI/Hub: "dragon-rage"
    de: PT.text.de.moves[id],
    en: PT.text.en.moves[id],
    type: typeIndex(d.type),
    cat: CAT[d.class],
    power: varPower ? 0 : d.power,
    ...(varPower ? { varPower: true } : {}),
    acc: d.accuracy,          // 0 = trifft immer
    pp: d.pp,
    prio: d.priority,
    effect: d.effect.type.replace(/^BATTLE_EFFECT_/, ''),
    chance: d.effect.chance,
    contact: d.flags.includes('MOVE_FLAG_MAKES_CONTACT'),
    descDe: moveDescDe.get(String(id)) || '',
    descEn: cleanText(d.description.join('')),
  };
  // Gegenprobe mit data-pt.js (PKHeX): [Typ, AP, Stärke, Genauigkeit, Klasse]
  const info = PT.moveInfo[id];
  if (info) {
    // variable Stärke: wir 0 + varPower, data-pt 0 oder 1 → beides als „v“ vergleichen
    const ours = [move.type, move.pp, varPower ? 'v' : move.power, move.acc, CAT_DATA_PT[move.cat]];
    info[2] = varPower && info[2] <= 1 ? 'v' : info[2];
    if (ours.join() !== info.join() && !KNOWN_DIFF[id])
      warn(`Attacke ${id} ${move.de}: pret ${ours.join('/')} ≠ data-pt ${info.join('/')}`);
  }
  if (!move.descDe) warn(`Attacke ${id} ${move.de}: keine deutsche Beschreibung`);
  moves.push(move);
}

// ── Fähigkeiten ──────────────────────────────────────────────────────────────
const abilities = [null];
for (let id = 1; id < ABILITIES.list.length; id++) {
  abilities.push({
    id,
    key: apiAbilityKey.get(id) || ABILITIES.list[id].replace(/^ABILITY_/, "").toLowerCase(),   // wie PokeAPI/Hub: "huge-power"
    de: PT.text.de.abilities[id],
    en: PT.text.en.abilities[id],
    descDe: abilityDescDe.get(String(id)) || '',
    descEn: abilityDescEn.get(String(id)) || '',
  });
  if (!abilities[id].descDe) warn(`Fähigkeit ${id} ${abilities[id].de}: keine deutsche Beschreibung`);
}

// ── Pokémon ──────────────────────────────────────────────────────────────────
const STAT_ORDER = ['hp', 'attack', 'defense', 'special_attack', 'special_defense', 'speed'];   // KP, Ang, Vert, SpAng, SpVert, Init
// PokeAPI-Wachstums-IDs zu pret-Namen (1 langsam, 2 mittel, 3 schnell, 4 mittel-langsam, 5 unregelmäßig, 6 schwankend)
const GROWTH_POKEAPI = { EXP_RATE_SLOW: '1', EXP_RATE_MEDIUM_FAST: '2', EXP_RATE_FAST: '3', EXP_RATE_MEDIUM_SLOW: '4',
  EXP_RATE_ERRATIC: '5', EXP_RATE_FLUCTUATING: '6' };

function evolution(e) {
  const [method, ...rest] = e;
  const target = rest[rest.length - 1];
  const params = rest.slice(0, -1);
  const out = { to: SPECIES.id[target], method: method.replace(/^EVO_/, '').toLowerCase() };
  for (const p of params) {
    if (typeof p === 'number') out.level = p;
    else if (p.startsWith('ITEM_')) out.item = ITEMS.id[p];
    else if (p.startsWith('MOVE_')) out.move = MOVES.id[p];
    else if (p.startsWith('SPECIES_')) out.species = SPECIES.id[p];
    else warn(`Unbekannter Entwicklungs-Parameter ${p}`);
  }
  // Schönheit und Level teilen sich das Zahlenfeld
  if (out.method === 'level_beauty') { out.beauty = out.level; delete out.level; }
  return out;
}

function speciesEntry(d) {
  return {
    types: [...new Set(d.types.map(typeIndex))],
    stats: STAT_ORDER.map(k => d.base_stats[k]),
    // gleiche Fähigkeit doppelt (Aquana, Libelldra …) nur einmal – so steht es auch in der ROM
    abilities: [...new Set(d.abilities.filter(a => a !== 'ABILITY_NONE').map(a => ABILITIES.id[a]))],
    catchRate: d.catch_rate,
    baseExp: d.base_exp_reward,
    evYield: STAT_ORDER.map(k => d.ev_yields[k]),
    gender: GENDER[d.gender_ratio],             // 0 nur ♂ … 254 nur ♀, 255 geschlechtslos; sonst Anteil ♀ = Wert/256
    growth: EXP_RATES.id[d.exp_rate],
    eggGroups: [...new Set(d.egg_groups.map(g => EGG_GROUPS.id[g]))],
    hatchCycles: d.hatch_cycles,
    friendship: d.base_friendship,
    heldItems: [d.held_items.common, d.held_items.rare].map(i => ITEMS.id[i]).filter(Boolean),
    learnset: {
      level: d.learnset.by_level.map(([lvl, m]) => [lvl, MOVES.id[m]]),
      tm: (d.learnset.by_tm || []).map(t => machineIndex[t]),
      tutor: (d.learnset.by_tutor || []).map(m => MOVES.id[m]),
      egg: (d.learnset.egg_moves || []).map(m => MOVES.id[m]),
    },
  };
}

// ── Formen ohne eigene Werte (aus PokeAPI) ───────────────────────────────────
// pret hat nur Formen mit eigenen Werten (Deoxys, Burmadame, Giratina, Shaymin, Rotom). Dazu kommen in Gen 4:
// Formeo (Wetter, nur im Kampf, anderer Typ), Arceus (Typ je Tafel), Kinoso (Sonne, nur im Kampf), Icognito (Buchstaben),
// Burmy (Umhänge), Schalellos/Gastrodon (Ost). Sie übernehmen die Werte der Grundform; nur Typ/Sprite/Name weichen ab.
// Sprite: eigener PokeAPI-Pokémon-Eintrag → dessen Nummer (Formeo 10013 …), sonst „<Art>-<Form>“ (201-b, 493-fire).
const VG_GEN4_LAST = 9;   // Platin – spätere Formen (Fee-Arceus …) nicht
const apiTypeKey = new Map(parseCsv(path.join(CSV_DIR, 'types.csv')).map(r => [r.id, r.identifier === 'unknown' ? 'mystery' : r.identifier]));
const typesByPokemon = new Map(), typesByForm = new Map();
for (const r of parseCsv(path.join(CSV_DIR, 'pokemon_types.csv'))) (typesByPokemon.get(r.pokemon_id) || typesByPokemon.set(r.pokemon_id, []).get(r.pokemon_id)).push(r);
for (const r of parseCsv(path.join(CSV_DIR, 'pokemon_form_types.csv'))) (typesByForm.get(r.pokemon_form_id) || typesByForm.set(r.pokemon_form_id, []).get(r.pokemon_form_id)).push(r);
const typeIdx = (rows) => rows.sort((a, b) => a.slot - b.slot).map(r => TYPE_KEYS.indexOf(apiTypeKey.get(r.type_id))).filter(t => t >= 0);

function addLookForms(id, entry) {
  const known = new Set((entry.forms || []).map(f => f.key));
  const extra = [];
  let baseRow = null;
  for (const f of pokeapiForms) {
    const p = pokeapiPokemon.find(x => x.id === f.pokemon_id);
    if (!p || p.species_id !== String(id) || +f.introduced_in_version_group_id > VG_GEN4_LAST) continue;
    const ownPokemon = p.is_default === '0';          // eigener Pokémon-Eintrag (Formeo-Wetter, Deoxys …)
    const isBase = !ownPokemon && f.is_default === '1';
    if (isBase) { baseRow = f; continue; }
    if (known.has(f.form_identifier)) continue;       // schon über pret drin (mit eigenen Werten)
    const types = typeIdx([...(typesByForm.get(f.id) || (ownPokemon ? typesByPokemon.get(p.id) : null) || [])]);
    extra.push({
      order: +f.form_order,
      key: f.form_identifier,
      de: formNamesDe.get(f.id) || f.form_identifier,
      en: formNamesEn.get(f.id) || f.form_identifier,
      sprite: ownPokemon ? p.id : `${id}-${f.form_identifier}`,
      look: true,                                     // keine eigenen Werte → Werte der Grundform
      ...(f.is_battle_only === '1' ? { battleOnly: true } : {}),
      ...(types.length && types.join() !== entry.types.join() ? { types } : {}),
    });
  }
  if (!extra.length) return;
  extra.sort((a, b) => a.order - b.order);           // Reihenfolge wie im Spiel (Arceus: Kampf, Flug, Gift …)
  entry.forms = [...(entry.forms || []), ...extra.map(({ order, ...f }) => f)];
  if (!entry.formDe && baseRow) {
    entry.formDe = formNamesDe.get(baseRow.id) || '';
    entry.formEn = formNamesEn.get(baseRow.id) || '';
  }
}

// Formen in Spiel-Reihenfolge, jede mit ihrer Spiel-Nummer „game“ (= Form-Feld im Pokémon-Datensatz, Grundform = 0):
// forms[i].game === i + 1. Quelle: PokeAPI form_order (Grundform = 1). Ausnahme Arceus: Form = Typ-Nummer im Spiel
// (pret), „???“ ist also Form 9 – PokeAPI sortiert sie ans Ende. Stimmt mit Hub SaveViewer/main.js (FORMS, ARCEUS) überein.
function orderForms(id, folder, entry) {
  if (!entry.forms) return;
  const ident = folder.replace(/_/g, '-');
  for (const f of entry.forms) {
    if (id === 493) f.game = PRET_TYPES.indexOf(f.key === 'unknown' ? 'mystery' : f.key);
    else {
      const row = formByIdent.get(`${ident}-${f.key}`);
      f.game = row ? Number(row.form_order) - 1 : -1;
    }
  }
  entry.forms.sort((a, b) => a.game - b.game);
  entry.forms.forEach((f, i) => { if (f.game !== i + 1) warn(`Form ${ident}-${f.key}: Spiel-Nr. ${f.game} ≠ Position ${i + 1}`); });
}

const defaultPokemon = new Map(pokeapiPokemon.filter(r => r.is_default === '1').map(r => [r.species_id, r]));
const pokemonByIdent = new Map(pokeapiPokemon.map(r => [r.identifier, r]));
const formByIdent = new Map(pokeapiForms.map(r => [r.identifier, r]));

const species = [null];
for (let id = 1; id < SPECIES.list.length; id++) {
  const folder = SPECIES.list[id].replace(/^SPECIES_/, '').toLowerCase();
  if (folder === 'egg' || folder === 'bad_egg') continue;
  const dir = path.join(PRET, 'res', 'pokemon', folder);
  const d = readJson(path.join(dir, 'data.json'));
  const api = defaultPokemon.get(String(id));
  const entry = {
    id,
    de: PT.text.de.species[id],
    en: PT.text.en.species[id],
    categoryDe: d.pokedex_data?.de?.category || '',
    categoryEn: (d.pokedex_data?.en?.category || '').replace(/ Pokémon$/, ''),
    heightDm: api ? Number(api.height) : null,
    // Weibchen sieht anders aus (Gen 4: 93 Pokémon, Liste aus Hub data-pt.js femaleSprites) → eigenes Sprite
    ...(PT.femaleSprites.includes(id) ? { femaleSprite: true } : {}),
    weightHg: api ? Number(api.weight) : null,
    ...speciesEntry(d),
    evolutions: (d.evolutions || []).map(evolution),
  };

  // Gegenprobe Basiswerte/Typen mit data-pt.js: [KP, Ang, Vert, Init, SpAng, SpVert, Typ1, Typ2, …]
  const p = PT.personal[id];
  if (p) {
    const ptStats = [p[0], p[1], p[2], p[4], p[5], p[3]];
    if (ptStats.join() !== entry.stats.join()) warn(`${id} ${entry.de}: Werte pret ${entry.stats} ≠ data-pt ${ptStats}`);
    const ptTypes = [...new Set([p[6], p[7]])];
    if (ptTypes.join() !== entry.types.join()) warn(`${id} ${entry.de}: Typen pret ${entry.types} ≠ data-pt ${ptTypes}`);
  }

  // Formen mit eigenen Werten (Deoxys, Burmadame, Giratina, Shaymin, Rotom)
  const formsDir = path.join(dir, 'forms');
  if (fs.existsSync(formsDir)) {
    const forms = [];
    const baseIdent = api ? api.identifier : folder;
    const baseForm = formByIdent.get(baseIdent);
    for (const f of fs.readdirSync(formsDir)) {
      const file = path.join(formsDir, f, 'data.json');
      if (!fs.existsSync(file)) continue;
      const fd = readJson(file);
      const ident = `${folder.replace(/_/g, '-')}-${f}`;
      const apiForm = pokemonByIdent.get(ident);
      const form = formByIdent.get(ident);
      if (!form) warn(`Form ${ident}: nicht in PokeAPI`);
      forms.push({
        key: f,
        de: form ? formNamesDe.get(form.id) || f : f,
        en: form ? formNamesEn.get(form.id) || f : f,
        sprite: String(apiForm ? apiForm.id : id),   // Sprite-Name bei PokeAPI (z. B. 10007 = Giratina-Urform)
        heightDm: apiForm ? Number(apiForm.height) : entry.heightDm,
        weightHg: apiForm ? Number(apiForm.weight) : entry.weightHg,
        ...speciesEntry(fd),
      });
    }
    if (forms.length) {
      entry.formDe = baseForm ? formNamesDe.get(baseForm.id) || '' : '';
      entry.formEn = baseForm ? formNamesEn.get(baseForm.id) || '' : '';
      entry.forms = forms;
    }
  }
  addLookForms(id, entry);
  orderForms(id, folder, entry);
  if (entry.heightDm == null) warn(`${id} ${entry.de}: keine Größe/Gewicht in PokeAPI`);
  species.push(entry);
}

// ── Fundorte (wilde Pokémon) aus der Hub-Karte (Karte/platin.json, erzeugt aus pret von Karte/tools/build-platin.js) ─
// Je Pokémon: { l: Ort-Nr., a: Teilbereich, m: Methode, p: Prozent, min, max }. Methoden wie in der Karte:
// morning/day/night (Gras je Tageszeit), surf, oldRod, goodRod, superRod, swarm (Schwarm), radar (Pokéradar),
// dualSlot (GBA-Spiel im Slot). Schwarm/Radar/GBA haben keine Prozente/Level.
const karte = readJson(path.join(HUB, 'Karte', 'platin.json'));
const locations = [];
const WILD_METHODS = ['morning', 'day', 'night', 'surf', 'oldRod', 'goodRod', 'superRod', 'swarm', 'radar', 'dualSlot'];
let wildCount = 0;
for (const loc of karte.locations) {
  if (!loc.wild || !loc.wild.length) continue;
  const l = locations.length;
  locations.push({ de: loc.de, en: loc.en, type: loc.type });
  for (const table of loc.wild) {
    for (const m of WILD_METHODS) {
      for (const e of table[m] || []) {
        const s = species[e.id];
        if (!s) { warn(`Fundort ${loc.de}: unbekanntes Pokémon ${e.id}`); continue; }
        // t = Begegnungstabelle (Nummer in pl_enc_data.narc) – ein Ort kann mehrere haben (Route 204 Süd/Nord);
        // später auch der Schlüssel, um wilde Pokémon einer Randomizer-ROM zuzuordnen
        const entry = { l, a: table.area || '', t: table.enc, m };
        if (e.p != null) Object.assign(entry, { p: e.p, min: e.min, max: e.max });
        (s.wild ||= []).push(entry);
        wildCount++;
      }
    }
    for (const k of Object.keys(table))
      if (!['area', 'enc', ...WILD_METHODS].includes(k)) warn(`Fundort ${loc.de}: unbekannte Methode ${k}`);
  }
}

// ── Sonstiges ────────────────────────────────────────────────────────────────
const eggGroups = EGG_GROUPS.list.map((k, i) => ({ key: k.replace(/^EGG_GROUP_/, '').toLowerCase(), de: eggGroupDe.get(String(i)) || '' }));
const growthRates = EXP_RATES.list.slice(0, 6).map(k => ({ key: k.replace(/^EXP_RATE_/, '').toLowerCase(), de: growthDe.get(GROWTH_POKEAPI[k]) || '' }));
// EP-Tabelle: Zeile = Level 0…100, Spalte = Wachstum in pret-Reihenfolge
const expCsv = fs.readFileSync(path.join(PRET, 'res', 'pokemon', '.shared', 'exp_tables.csv'), 'utf8').trim().split(/\r?\n/);
const expHeader = expCsv[0].split(',');
const expRows = expCsv.slice(1).map(l => l.split(',').map(Number));
const expTables = EXP_RATES.list.slice(0, 6).map(k => {
  const col = expHeader.findIndex(h => h.trim() === k.replace(/^EXP_RATE_/, '').toLowerCase());
  if (col < 0) { warn(`EP-Tabelle ${k} fehlt`); return []; }
  return expRows.map(r => r[col]);
});
// Wesen in Spiel-Reihenfolge (Nr. = PID % 25): steigt Nr./5, sinkt Nr.%5 in der Reihenfolge Ang, Vert, Init, SpAng, SpVert
const natures = PT.text.de.natures.map((de, i) => ({ de, en: PT.text.en.natures[i] }));
const items = [];
for (let id = 0; id < ITEMS.list.length; id++) items.push({ de: PT.text.de.items[id] || '', en: PT.text.en.items[id] || '' });

const tutors = readJson(path.join(PRET, 'res', 'pokemon', 'move_tutors.json'))
  .map(t => ({ move: MOVES.id[t.move], location: t.location.replace(/^TUTOR_LOCATION_/, '').toLowerCase() }));

// Gen-4-Zeichentabelle (Spitznamen, OT-Namen im Spielstand/RAM): chars[Code] = Zeichen, "" = keins. Aus Hub data-pt.js
// (dort nach PKHeX); gelesen wird wie dort mit charAt, Platzhalter U+FFFF wird zu "".
const chars = Array.from({ length: PT.chars.length }, (_, i) => PT.chars.charAt(i)).map(c => c === '￿' ? '' : c);
// Fang-/Ei-Orte im Pokémon-Datensatz (Feld 0x44/0x46 bzw. 0x7E/0x80): Nummer ≥ 3000 → Tabelle "3000", ≥ 2000 → "2000",
// sonst "0" (wie Hub HubSave.locName). Andere Liste als „locations“ (das sind die Orte mit wilden Pokémon aus der Karte).
const metLocations = Object.fromEntries([0, 2000, 3000].map(b => [String(b),
  PT.text.de['loc' + b].map((de, i) => ({ de, en: PT.text.en['loc' + b][i] || '' }))]));

// Karten (Map-Header): Der Spielstand hat die aktuelle Karte des Spielers bei General +0x1280 (CLAUDE.md 8.3), Nummer =
// Eintrag in pret generated/map_headers.txt. Je Karte: `loc` = Ortsname (= Nummer im Fangort-Feld, metLocations "0" –
// das Spiel schreibt beim Fangen genau diesen Wert, MapHeader_GetMapLabelTextID), `type` (outdoors, town, indoors,
// cave, underground, none), `wild` = Karte hat wilde Pokémon (res/field/maps/<karte>/encounters.json).
const locNames = readJson(path.join(PRET, 'res', 'text', 'location_names.json')).messages;
const locNameIds = locNames.map(m => m.id);
locNames.forEach((m, i) => {
  const en = (metLocations['0'][i] || {}).en || '';
  const pretEn = m.en_US || '';
  if (en.toLowerCase().replace(/[^a-z0-9]/g, '') !== pretEn.replace(/\{[^}]*\}/g, '').toLowerCase().replace(/[^a-z0-9]/g, ''))
    warn(`Ortsname ${i}: Hub „${en}“ ≠ pret „${pretEn}“`);
});
const MAP_TYPES = { MAP_TYPE_OUTDOORS: 'outdoors', MAP_TYPE_TOWN_CITY: 'town', MAP_TYPE_INDOORS: 'indoors',
  MAP_TYPE_CAVE: 'cave', MAP_TYPE_UNDERGROUND: 'underground', MAP_TYPE_NONE: 'none' };
const maps = [];
for (const name of lines(path.join(PRET, 'generated', 'map_headers.txt'))) {
  if (!name.startsWith('MAP_HEADER_') || name.includes('=') || name === 'MAP_HEADER_COUNT') break;
  const key = name.replace(/^MAP_HEADER_/, '').toLowerCase();
  const dir = path.join(PRET, 'res', 'field', 'maps', key);
  const h = readJson(path.join(dir, 'header.json'));
  const loc = locNameIds.indexOf(h.locationName);
  if (loc < 0) warn(`Karte ${key}: Ortsname ${h.locationName} unbekannt`);
  if (!(h.mapType in MAP_TYPES)) warn(`Karte ${key}: Kartentyp ${h.mapType} unbekannt`);
  maps.push({ key, loc: Math.max(loc, 0), type: MAP_TYPES[h.mapType] || 'none', wild: fs.existsSync(path.join(dir, 'encounters.json')) });
}
if (maps[391]?.key !== 'route_219' || maps[342]?.key !== 'route_201') warn('Karten: Route 201/219 nicht an Nr. 342/391');

// Orte für die Erstbegegnung (Phase 8, CLAUDE.md 10.1): Hub locations.js encounterList('platin') (Routen und Gebiete mit
// Begegnungen) plus Orte mit wilden Pokémon, die dort als Stadt fehlen (Surfen/Angeln, z. B. Zweiblattdorf), einsortiert
// nach der Hub-Spielreihenfolge LOCATION_ORDER. Je Ort die Fangort-Nummern (`locs`), über die Hub-Namen von
// SaveViewer/main.js DUO_ROUTE_ALIAS.pt (wie duoRoute()). Orte ohne Fangort-Nummer (Starter, Sendeturm/Geschenk,
// Wandernde Pokémon, Turm der Ruhenden – im Spiel „Route 209“) fallen weg; die Starter-Zeile macht die App selbst.
const locCtx = { window: {} };
vm.createContext(locCtx);
vm.runInContext(fs.readFileSync(path.join(HUB, 'locations.js'), 'utf8'), locCtx);
const HubLoc = locCtx.window.PokeHubLocations;
const aliasSrc = fs.readFileSync(path.join(HUB, 'SaveViewer', 'main.js'), 'utf8').match(/DUO_ROUTE_ALIAS\s*=\s*\{\s*pt:\s*(\{[^}]*\})/);
if (!aliasSrc) throw new Error('DUO_ROUTE_ALIAS.pt in SaveViewer/main.js nicht gefunden');
const routeAlias = JSON.parse(aliasSrc[1].replace(/'/g, '"').replace(/,\s*\}/, '}'));
const wildLocs = new Set(maps.filter(m => m.wild && m.loc).map(m => m.loc));
const routeOf = {};   // Hub-Name → Fangort-Nummern
metLocations['0'].forEach((e, i) => {
  if (!e.de) return;
  const name = routeAlias[e.de] || e.de;
  (routeOf[name] = routeOf[name] || []).push(i);
});
const hubList = HubLoc.encounterList('platin');
const extraNames = Object.keys(routeOf).filter(n => !hubList.includes(n) && routeOf[n].some(l => wildLocs.has(l)));
const order = HubLoc.LOCATION_ORDER.platin;
for (const n of extraNames) if (!order.includes(n)) warn(`Ort ${n} (wilde Pokémon) fehlt in Hub LOCATION_ORDER – hinten angehängt`);
const inOrder = order.filter(n => hubList.includes(n) || extraNames.includes(n));
const routeNames = [...inOrder, ...hubList.filter(n => !inOrder.includes(n)), ...extraNames.filter(n => !inOrder.includes(n))];
const routes = routeNames.filter(n => routeOf[n]).map(name => ({ name, locs: routeOf[name] }));
for (const l of wildLocs) if (!routes.some(r => r.locs.includes(l))) warn(`Fangort ${l} (${metLocations['0'][l].de}) hat wilde Pokémon, aber keinen Ort in der Liste`);
// Orte ohne wilde Pokémon (Städte …) in der Spielreihenfolge: hinter welchem Ort der Liste sie liegen (`after`,
// −1 = vor dem ersten) – damit die Seite „Begegnungen“ in Jubelstadt zeigt: Route 202 · du bist hier · Route 203
const placeAnchors = [];
{
  let last = -1;
  for (const name of order) {
    const ri = routes.findIndex(r => r.name === name);
    if (ri >= 0) { last = ri; continue; }
    if (routeOf[name]) placeAnchors.push({ name, locs: routeOf[name], after: last });
  }
}

// Level-Caps in Platin-Arenenreihenfolge (Werte, Typ, Top Vier aus Hub Duo/level-caps.js 'platin') mit deutschen Namen
// (Hub RunDashboard/app.js, platin.de – gleiche Reihenfolge, über die englischen Namen geprüft).
// Nächster Cap im Spiel = Eintrag Nr. „Anzahl Orden“ (die Arenen in Platin sind fest in dieser Reihenfolge).
const capCtx = { document: { addEventListener() {}, getElementById() { return null; } }, window: {},
  localStorage: { getItem() { return null; }, setItem() {} } };
vm.createContext(capCtx);
vm.runInContext(fs.readFileSync(path.join(HUB, 'Duo', 'level-caps.js'), 'utf8') + '\nthis.LEVEL_CAPS = LEVEL_CAPS;', capCtx);
const dashNames = fs.readFileSync(path.join(HUB, 'RunDashboard', 'app.js'), 'utf8')
  .match(/platin:\s*\{\s*de:\s*(\[[^\]]*\]),\s*en:\s*(\[[^\]]*\])/);
if (!dashNames) throw new Error('Deutsche Namen der Arenaleiter in RunDashboard/app.js nicht gefunden');
const nameList = s => JSON.parse(s.replace(/'/g, '"'));
const leadersDe = nameList(dashNames[1]), leadersEn = nameList(dashNames[2]);
const levelCaps = capCtx.LEVEL_CAPS.platin.entries.map((e, i) => {
  if (leadersEn[i] !== e.name) warn(`Level-Cap ${i}: ${e.name} ≠ Run-Dashboard ${leadersEn[i]}`);
  return { cap: e.cap, de: leadersDe[i] || e.name, en: e.name, type: e.type || '', final: !!e.isE4 };
});

// Story-Kämpfe (Run-Seite): Hub Bosse/bosses.json `story` (aus pret/pokeplatinum, Spielreihenfolge) mit deutschen Klassen und
// Namen aus Hub Karte/trainer-classes.js. Je Kampf die Trainer-IDs (Rivale/Galaktik je nach Starter verschieden; Flag
// „besiegt“ später darüber), höchstes Level im Gegner-Team (in allen Varianten gleich – geprüft), Level-Cap-Eintrag
// (Arenen + Top Vier + Champion der Reihe nach = levelCaps) und Orden-Bit der Arenen (Hub SaveViewer/hub-save.js `badges`:
// Arenen-Reihenfolge mit Bit und Stadt; Stadt gegen den Ort des Kampfs geprüft).
const bosses = readJson(path.join(HUB, 'Bosse', 'bosses.json'));
const tcCtx = { window: {} };
vm.createContext(tcCtx);
vm.runInContext(fs.readFileSync(path.join(HUB, 'Karte', 'trainer-classes.js'), 'utf8'), tcCtx);
const TC = tcCtx.window.TrainerClasses;
const hsCtx = { window: {} };
vm.createContext(hsCtx);
vm.runInContext(fs.readFileSync(path.join(HUB, 'SaveViewer', 'hub-save.js'), 'utf8'), hsCtx);
const gymBadges = hsCtx.window.HubSave.get('pt').badges;
const metName = id => (metLocations['0'][id] || {}).de;

// Woran der Spielstand einen Story-Kampf als gewonnen erkennt (CLAUDE.md 8.4). Story-Kämpfe setzen das Trainer-Flag
// „besiegt“ NICHT, sondern eigene Marker aus den pret-Skripten (res/field/maps/<karte>/scripts.s) – jeder wird nur nach dem
// Sieg auf den Wert gesetzt, andere Schreibstellen setzen kleinere Werte → „Var ≥ min“ bzw. „Flag gesetzt“.
// Arenen: Orden. Rivale Route 201: Kampf direkt nach der Starter-Wahl → „Team vorhanden“. Speersäule = ein Doppelkampf.
// Top-Vier-Flags löscht das Spiel beim Betreten des Liga-Centers (nach einer Niederlage wieder ab Herbaro) – gewollt.
const VF = enumList('vars_flags.txt');
for (const [name, want] of [['VARS_START', 0x4000], ['VARS_END', 0x4120], ['TRAINER_DEFEATED_FLAGS_START', 0x550]])
  if (VF[name] !== want) warn(`vars_flags.txt: ${name} = ${VF[name]}, erwartet ${want} (Offsets in core/save_block.h prüfen)`);
const STORY_DONE = {
  RIVAL_ROUTE_201: { party: true },
  RIVAL_ROUTE_203: ['VAR_ROUTE_203_RIVAL_STATE', 1],
  COMMANDER_MARS_VALLEY_WINDWORKS: ['VAR_VALLEY_WINDWORKS_STATE', 2],
  COMMANDER_JUPITER_TEAM_GALACTIC_ETERNA_BUILDING: 'FLAG_TEAM_GALACTIC_LEFT_ETERNA_BUILDING',
  RIVAL_ROUTE_209: ['VAR_ROUTE_209_GATE_TO_HEARTHOME_CITY_STATE', 2],
  RIVAL_PASTORIA_CITY: ['VAR_PASTORIA_CITY_STATE', 2],
  GALACTIC_BOSS_CYRUS_CELESTIC_TOWN_RUINS: ['VAR_CELESTIC_TOWN_STATE', 1],
  RIVAL_CANALAVE_CITY: ['VAR_CANALAVE_CITY_STATE', 1],
  COMMANDER_MARS_LAKE_VERITY: 'FLAG_TEAM_GALACTIC_LEFT_LAKE_VERITY',
  COMMANDER_SATURN_VALOR_CAVERN: 'FLAG_DEFEATED_COMMANDER_SATURN_VALOR_CAVERN',
  COMMANDER_SATURN_GALACTIC_HQ: 'FLAG_DEFEATED_GALACTIC_HQ_CONTROL_ROOM_SATURN',
  GALACTIC_BOSS_CYRUS_GALACTIC_HQ: ['VAR_GALACTIC_HQ_4F_STATE', 1],
  COMMANDER_JUPITER_SPEAR_PILLAR: ['VAR_SPEAR_PILLAR_STATE', 2],
  COMMANDER_MARS_SPEAR_PILLAR: ['VAR_SPEAR_PILLAR_STATE', 2],
  RIVAL_POKEMON_LEAGUE: ['VAR_RIVAL_BEAT_SUNYSHORE_GYM', 1],
  ELITE_FOUR_AARON: 'FLAG_DEFEATED_AARON',
  ELITE_FOUR_BERTHA: 'FLAG_DEFEATED_BERTHA',
  ELITE_FOUR_FLINT: 'FLAG_DEFEATED_FLINT',
  ELITE_FOUR_LUCIAN: 'FLAG_DEFEATED_LUCIAN',
  CHAMPION_CYNTHIA: 'FLAG_DEFEATED_CYNTHIA',
};
function storyDone(key, badge) {
  if (badge >= 0) return { kind: 'badge', id: badge };
  const m = STORY_DONE[key];
  if (!m) { warn(`Kampf ${key}: kein Marker „geschafft“ (STORY_DONE)`); return { kind: 'none' }; }
  if (m.party) return { kind: 'party' };
  const [name, min] = Array.isArray(m) ? m : [m, 1];
  if (!(name in VF)) { warn(`Kampf ${key}: ${name} nicht in vars_flags.txt`); return { kind: 'none' }; }
  const id = VF[name];
  if (name.startsWith('VAR_')) {
    if (id < 0x4000 || id >= VF.VARS_END) warn(`Kampf ${key}: ${name} = ${id} ist keine gespeicherte Variable`);
    return { kind: 'var', id, min };
  }
  if (id >= 0xB60) warn(`Kampf ${key}: ${name} = ${id} ist kein gespeichertes Flag`);
  return { kind: 'flag', id };
}
for (const key of Object.keys(STORY_DONE))
  if (!bosses.story.some(f => f.key === key)) warn(`STORY_DONE: ${key} gibt es nicht in bosses.json`);

let capNo = 0, gymNo = 0;
const fights = bosses.story.map(f => {
  const ids = Object.entries(f.ids);
  const t = bosses.trainers[ids[0][1]];
  const aces = ids.map(([, id]) => Math.max(...bosses.trainers[id].p.map(p => p[2])));
  if (new Set(aces).size > 1) warn(`Kampf ${f.key}: Höchstlevel je Starter verschieden (${aces.join('/')}) – nehme das höchste`);
  const loc = bosses.locs[t.l] || { de: '', en: '' };
  const out = {
    key: f.key, cls: t.c,
    kind: { de: TC.className(t.c, false), en: TC.className(t.c, true) },
    name: { de: TC.trainerName(t.n, false, t.c), en: TC.trainerName(t.n, true, t.c) },
    place: { de: loc.de, en: loc.en },
    rival: t.c === 'RIVAL',
    ids: ids.map(([, id]) => id),
    ace: Math.max(...aces),
    cap: -1, badge: -1,
    sprite: t.c.toLowerCase(),   // Trainer-Bild im Hub-Boss-Planer (trainerSprites unten)
  };
  if (/^(LEADER|ELITE_FOUR|CHAMPION)_/.test(t.c)) {
    const c = levelCaps[capNo];
    if (!c || c.en.replace(/^(Champion|Crasher) /, '') !== t.n) warn(`Kampf ${f.key}: Level-Cap ${capNo} passt nicht (${c && c.en} ≠ ${t.n})`);
    out.cap = capNo++;
  }
  if (t.c.startsWith('LEADER_')) {
    const b = gymBadges[gymNo++];
    if (!b || metName(b.city) !== loc.de) warn(`Kampf ${f.key}: Orden-Stadt ${b && metName(b.city)} ≠ ${loc.de}`);
    out.badge = b ? b.bit : -1;
  }
  out.done = storyDone(f.key, out.badge);
  return out;
});
if (capNo !== levelCaps.length) warn(`Kämpfe: ${capNo} Cap-Kämpfe, aber ${levelCaps.length} Level-Caps`);
if (gymNo !== 8) warn(`Kämpfe: ${gymNo} Arenen statt 8`);

// ── Schreiben (ein Eintrag pro Zeile, damit Änderungen in Git lesbar bleiben) ─
const data = {
  format: 1,
  game: 'platinum',           // Schlüssel wie in src/nuzlocke/core/games.cpp
  gameName: 'Platin',
  generatedBy: 'tools/pokehub/gen-data-pt.mjs',
  // Bilder für die Run-Seite: Trainer = trainerSprites + fights[].sprite + „.png“ (Hub Bosse/sprites), Orden je Bit
  // (PokeAPI sprites/badges 25 Kohle … 32 Leuchtfeuer, gleiche Reihenfolge wie die Bits im Spielstand)
  trainerSprites: 'https://nicoczieczor.github.io/Pokemon-Hub/Bosse/sprites/',
  badgeImages: Array.from({ length: 8 }, (_, bit) => `https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/badges/${25 + bit}.png`),
  types, typeChart, eggGroups, growthRates, expTables, natures, machines, tutors, items, abilities, moves, locations,
  chars, metLocations, maps, routes, placeAnchors, levelCaps, fights, species,
};
const listKeys = new Set(['types', 'typeChart', 'eggGroups', 'growthRates', 'expTables', 'natures', 'machines', 'tutors', 'items', 'abilities', 'moves', 'locations', 'maps', 'routes', 'placeAnchors', 'levelCaps', 'fights', 'species']);
const list = (v, indent) => `[\n${v.map(x => indent + JSON.stringify(x)).join(',\n')}\n${indent.slice(2)}]`;
const body = Object.entries(data).map(([k, v]) => {
  if (listKeys.has(k)) return `  ${JSON.stringify(k)}: ${list(v, '    ')}`;
  if (k === 'metLocations')
    return `  ${JSON.stringify(k)}: {\n${Object.entries(v).map(([b, l]) => `    ${JSON.stringify(b)}: ${list(l, '      ')}`).join(',\n')}\n  }`;
  return `  ${JSON.stringify(k)}: ${JSON.stringify(v)}`;
}).join(',\n');
fs.mkdirSync(path.dirname(OUT), { recursive: true });
fs.writeFileSync(OUT, `{\n${body}\n}\n`);

console.log(`Geschrieben: ${OUT} (${(fs.statSync(OUT).size / 1024).toFixed(0)} KB)`);
console.log(`  ${species.length - 1} Pokémon, ${moves.length - 1} Attacken, ${abilities.length - 1} Fähigkeiten, ${machines.length} TM/VM, ${types.length} Typen`);
console.log(`  ${locations.length} Orte mit wilden Pokémon, ${wildCount} Fundort-Einträge, ${species.filter(s => s && s.wild).length} Pokémon wild anzutreffen`);
if (warnings.length) {
  console.log(`\n${warnings.length} Hinweise:`);
  for (const w of warnings) console.log('  - ' + w);
}
