#!/usr/bin/env node
/*
 * PokéHub Emu – erzeugt die eingebauten Originaldaten von Schwarz 2 / Weiß 2 (src/nuzlocke/data/b2w2-original.json).
 * Gegenstück zu gen-data-pt.mjs (Platin). Wird nur von Hand ausgeführt; das Ergebnis liegt im Repo.
 *
 * Quellen (nichts davon von Hand abgetippt):
 *  - fuddlesworth/pokebw2 (Quellcode-Nachbau von Schwarz 2 / Weiß 2, US-ROM): Basiswerte, Typen, Fähigkeiten (auch die
 *    versteckte), Fangrate, Eigruppen, Wachstum, getragene Items, Entwicklungen, Learnsets (Level, TM/VM, Tutor, Ei),
 *    Formen mit eigenen Werten, Attacken (Typ, Klasse, Stärke, Genauigkeit, AP, Priorität, Effekt), TM-Liste
 *    (src/pml/pml_item.c), wilde Pokémon je Begegnungstabelle (beide Editionen, Jahreszeiten), Zonen → Ort,
 *    englische Namen und Beschreibungen, deutsche Pokémon-Namen/Kategorien, Trainer (für die Level-Caps).
 *  - Deutsche Weiß-2-ROM (IRDD, nur lokal, nie ins Repo): deutsche Namen von Attacken, Fähigkeiten, Items, Typen, Wesen,
 *    Orten, Arenaleitern/Top Vier, deutsche Beschreibungen von Attacken und Fähigkeiten (Textarchiv a/0/0/2, Nummern
 *    der Textbanken aus pokebw2 generated/text_banks.txt).
 *  - Pokémon Hub: Duo/level-caps.js („schwarz2-weiss2“: Caps, Typen, Top Vier), DamageCalc/mechanics.js (Typentabelle
 *    Gen 5), Karte/unova-b2w2.json (Ortsart route/town/city/place).
 *  - PokeAPI-CSV: Schlüssel von Attacken/Fähigkeiten („dragon-rage“ wie im Hub), Formen (Schlüssel, Reihenfolge,
 *    deutsche/englische Formnamen, Sprite-Nummern).
 *  - pt-original.json (Platin, gleiche Tabellen in Gen 4 und 5): Eigruppen- und Wachstumsnamen, EP-Tabellen.
 *  Bewusst NICHT übernommen: Pokédex-Einträge (Fließtext aus dem Spiel).
 *
 * Aufruf (Node 18+, aus dem Repo-Ordner):
 *   node tools/pokehub/gen-data-b2w2.mjs --pokebw2 <pokebw2> --pokeapi <csv-ordner> --hub <PokemonHub-PWA> --rom <Weiss2-DE.nds>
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
for (const k of ['pokebw2', 'pokeapi', 'hub', 'rom']) {
  if (!args[k]) { console.error(`Fehlt: --${k} <pfad>`); process.exit(1); }
}
const BW2 = path.resolve(args.pokebw2);
const CSV_DIR = path.resolve(args.pokeapi);
const HUB = path.resolve(args.hub);
const ROM = path.resolve(args.rom);
const OUT = path.resolve(args.out || 'src/nuzlocke/data/b2w2-original.json');
const PT_FILE = path.resolve(args.pt || 'src/nuzlocke/data/pt-original.json');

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

// Spieltext aufräumen: Zeilenumbrüche, doppelte Leerzeichen
const cleanText = (s) => String(s || '').replace(/­\s*/g, '').replace(/-\n(?=[a-zäöü])/g, '')
  .replace(/[\n\f\r]+/g, ' ').replace(/\s{2,}/g, ' ').trim();

// pokebw2 generated/*.txt: Aufzählung wie ein C-enum – jede Zeile = vorige + 1, „X = Y“ setzt auf Y; „#“ = Kommentar.
// Liefert Name → Nummer und (ohne Aliasse wie ITEM_LAST) Nummer → Name.
function enumList(name) {
  const id = {}, list = [];
  let n = -1;
  for (const l of lines(path.join(BW2, 'generated', name))) {
    if (l.startsWith('#')) continue;
    const [k, v] = l.split(/\s*=\s*/);
    if (v === undefined) n++;
    else if (/^(0x[0-9a-f]+|\d+)$/i.test(v)) n = Number(v);
    else if (v in id) n = id[v];
    else { warn(`${name}: ${k} = ${v} – unbekannter Name`); n++; }
    id[k] = n;
    if (list[n] === undefined) list[n] = k;
  }
  return { id, list };
}
const lower = (constName, prefix) => constName.slice(prefix.length).toLowerCase();

// ── Deutsche Texte aus der ROM (Gen 5: Textarchiv a/0/0/2, UTF-16, rückwärts mit rollendem Schlüssel verschlüsselt) ─
function openRom(file) {
  const rom = fs.readFileSync(file);
  const u16 = o => rom.readUInt16LE(o), u32 = o => rom.readUInt32LE(o);
  const fntOff = u32(0x40), fatOff = u32(0x48), ids = new Map();
  (function walk(dir, prefix, depth) {
    if (depth > 16) return;
    const e = fntOff + (dir & 0xFFF) * 8;
    let o = fntOff + u32(e), fid = u16(e + 4);
    for (;;) {
      const len = rom[o++];
      if (!len) break;
      const name = rom.toString('latin1', o, o + (len & 0x7F)); o += len & 0x7F;
      if (len & 0x80) { const sub = u16(o); o += 2; walk(sub, prefix + name + '/', depth + 1); }
      else ids.set(prefix + name, fid++);
    }
  })(0xF000, '', 0);
  return {
    code: rom.toString('latin1', 0xC, 0x10),
    file(p) {
      const id = ids.get(p);
      if (id == null) throw new Error('Datei fehlt in der ROM: ' + p);
      return rom.subarray(u32(fatOff + id * 8), u32(fatOff + id * 8 + 4));
    },
  };
}
function narc(b) {
  if (b.toString('latin1', 0, 4) !== 'NARC') throw new Error('kein NARC');
  let off = 16;
  const btaf = b.readUInt32LE(off + 4), n = b.readUInt16LE(off + 8), list = [];
  for (let i = 0; i < n; i++) list.push([b.readUInt32LE(off + 12 + i * 8), b.readUInt32LE(off + 16 + i * 8)]);
  off += btaf; off += b.readUInt32LE(off + 4);
  const data = off + 8;
  return list.map(([s, e]) => b.subarray(data + s, data + e));
}
// Sonderzeichen der Gen-5-Schrift: ♂/♀ liegen auf eigenen Codes
const GEN5_CHARS = { 0x246D: '♂', 0x246E: '♀' };
function decodeBank(buf) {
  const entries = buf.readUInt16LE(2), sec = buf.readUInt32LE(12), out = [];
  for (let i = 0; i < entries; i++) {
    const at = sec + 4 + i * 8, off = sec + buf.readUInt32LE(at), len = buf.readUInt16LE(at + 4);
    const dec = new Array(len);
    let key = buf.readUInt16LE(off + (len - 1) * 2) ^ 0xFFFF;
    for (let k = len - 1; k >= 0; k--) { dec[k] = buf.readUInt16LE(off + k * 2) ^ key; key = ((key >> 3) | (key << 13)) & 0xFFFF; }
    let s = '';
    if (dec[0] === 0xF100) {
      // komprimiert (Trainernamen): 9 Bit je Zeichen, über 16-Bit-Wörter fortlaufend, Ende = 0x1FF
      let cont = 0, bit = 0;
      outer: for (let q = 1; q < len; q++) {
        cont |= dec[q] << bit; bit += 16;
        while (bit >= 9) { const v = cont & 0x1FF; cont >>>= 9; bit -= 9; if (v === 0x1FF) break outer; s += String.fromCharCode(v); }
      }
    } else {
      for (let k = 0; k < len; k++) {
        const c = dec[k];
        if (c === 0xFFFF) break;
        if (c === 0xFFFE) { s += '\n'; continue; }
        if (c === 0xF000) { s += '{}'; k += 2 + (dec[k + 2] || 0); continue; }   // Befehl (Name einsetzen …): Art, Anzahl, Argumente
        s += GEN5_CHARS[c] || String.fromCharCode(c);
      }
    }
    out.push(s);
  }
  return out;
}
const rom = openRom(ROM);
if (rom.code !== 'IRDD' && rom.code !== 'IRED') warn(`ROM ${rom.code}: erwartet wird eine deutsche Schwarz-2-/Weiß-2-ROM (IRDD/IRED)`);
const TEXT_BANKS = enumList('text_banks.txt').id;
const textArchive = narc(rom.file('a/0/0/2'));
const bankCache = new Map();
function bank(name) {
  if (!(name in TEXT_BANKS)) throw new Error('Textbank fehlt in text_banks.txt: ' + name);
  if (!bankCache.has(name)) bankCache.set(name, decodeBank(textArchive[TEXT_BANKS[name]]));
  return bankCache.get(name);
}

// ── Konstanten ───────────────────────────────────────────────────────────────
const SPECIES = enumList('species.txt');
const MOVES = enumList('moves.txt');
const ITEMS = enumList('items.txt');
const ABILITIES = enumList('abilities.txt');
const NATURES = enumList('natures.txt');
const TYPES = enumList('types.txt');
const PLACES = enumList('places.txt');
const ZONES = enumList('zones.txt');
const ENCOUNTERS = enumList('encounters.txt');
const TRAINERS = enumList('trainers.txt');
const LAST_SPECIES = SPECIES.id.SPECIES_GENESECT;
if (LAST_SPECIES !== 649) warn(`SPECIES_GENESECT = ${LAST_SPECIES}, erwartet 649`);

// Typen in Spiel-Reihenfolge (0 Normal … 16 Unlicht). Gen 5 hat kein „???“ mehr (Fluch ist Geist).
const TYPE_KEYS = TYPES.list.slice(0, 17).map(k => lower(k, 'TYPE_'));
const typeIndex = (t) => {
  const i = TYPE_KEYS.indexOf(lower(t, 'TYPE_'));
  if (i < 0) throw new Error('Unbekannter Typ ' + t);
  return i;
};
const typeDe = bank('TEXT_BANK_TYPE_NAMES');
const types = TYPE_KEYS.map((key, i) => ({ key, de: typeDe[i], en: readJson(path.join(BW2, 'res', 'types', key + '.json')).name }));
const DMG = require(path.join(HUB, 'DamageCalc', 'mechanics.js'));
const chart5 = DMG.chartFor(5);
const typeChart = TYPE_KEYS.map(atk => TYPE_KEYS.map(def => (chart5[atk] && chart5[atk][def] !== undefined) ? chart5[atk][def] : 1));
for (const k of Object.keys(chart5)) if (!TYPE_KEYS.includes(k)) warn(`Typentabelle Hub: unbekannter Typ ${k}`);

// ── PokeAPI ──────────────────────────────────────────────────────────────────
const LANG_DE = '6', LANG_EN = '9';
const VG_B2W2 = 14;
const pokeapiPokemon = parseCsv(path.join(CSV_DIR, 'pokemon.csv'));
const pokeapiForms = parseCsv(path.join(CSV_DIR, 'pokemon_forms.csv'));
const formNames = parseCsv(path.join(CSV_DIR, 'pokemon_form_names.csv'));
const formNamesDe = new Map(formNames.filter(r => r.local_language_id === LANG_DE).map(r => [r.pokemon_form_id, r.form_name]));
const formNamesEn = new Map(formNames.filter(r => r.local_language_id === LANG_EN).map(r => [r.pokemon_form_id, r.form_name]));
const apiMoveKey = new Map(parseCsv(path.join(CSV_DIR, 'moves.csv')).map(r => [Number(r.id), r.identifier]));
const apiAbilityKey = new Map(parseCsv(path.join(CSV_DIR, 'abilities.csv')).map(r => [Number(r.id), r.identifier]));
const apiTypeKey = new Map(parseCsv(path.join(CSV_DIR, 'types.csv')).map(r => [r.id, r.identifier]));
const typesByPokemon = new Map(), typesByForm = new Map();
for (const r of parseCsv(path.join(CSV_DIR, 'pokemon_types.csv'))) (typesByPokemon.get(r.pokemon_id) || typesByPokemon.set(r.pokemon_id, []).get(r.pokemon_id)).push(r);
for (const r of parseCsv(path.join(CSV_DIR, 'pokemon_form_types.csv'))) (typesByForm.get(r.pokemon_form_id) || typesByForm.set(r.pokemon_form_id, []).get(r.pokemon_form_id)).push(r);
const apiTypes = (rows) => [...rows].sort((a, b) => a.slot - b.slot).map(r => TYPE_KEYS.indexOf(apiTypeKey.get(r.type_id))).filter(t => t >= 0);

// ── Platin-Daten: Tabellen, die in Gen 4 und 5 gleich sind ───────────────────
const PT = readJson(PT_FILE);
const eggGroups = PT.eggGroups;
const growthRates = PT.growthRates;
const expTables = PT.expTables;
const EGG_ALIAS = { humanshape: 'human_like' };
const eggIndex = (g) => {
  const key = lower(g, 'EGG_GROUP_');
  const i = eggGroups.findIndex(e => e.key === (EGG_ALIAS[key] || key));
  if (i < 0) warn(`Eigruppe ${g} unbekannt`);
  return i;
};
const growthIndex = (g) => {
  const i = growthRates.findIndex(e => e.key === lower(g, 'GROWTH_'));
  if (i < 0) warn(`Wachstum ${g} unbekannt`);
  return Math.max(i, 0);
};

// ── TM/VM → Attacke (pokebw2 src/pml/pml_item.c: TM01–TM92, VM01–VM06, TM93–TM95) ─
const itemSrc = fs.readFileSync(path.join(BW2, 'src', 'pml', 'pml_item.c'), 'utf8');
const tmList = itemSrc.match(/TM_MOVE_LIST\[\]\s*=\s*\{([^}]*)\}/);
if (!tmList) throw new Error('TM_MOVE_LIST in pml_item.c nicht gefunden');
const tmMoves = tmList[1].split(',').map(s => s.trim()).filter(Boolean).filter(m => m !== 'MOVE_NONE');
if (tmMoves.length !== 101) warn(`TM_MOVE_LIST: ${tmMoves.length} Einträge statt 101`);
const gameTm = (i) => i < 92 ? `TM${String(i + 1).padStart(2, '0')}` : i < 98 ? `HM${String(i - 91).padStart(2, '0')}` : `TM${i - 98 + 93}`;
// In der App: erst TM01–TM95, dann VM01–VM06
const machines = tmMoves.map((m, i) => ({ name: gameTm(i), move: MOVES.id[m] }))
  .sort((a, b) => (a.name[0] === 'H') - (b.name[0] === 'H') || a.name.localeCompare(b.name));
const machineIndex = Object.fromEntries(machines.map((m, i) => [m.name, i]));

// ── Attacken ─────────────────────────────────────────────────────────────────
const CAT = { MOVE_CATEGORY_STATUS: 'status', MOVE_CATEGORY_PHYSICAL: 'phys', MOVE_CATEGORY_SPECIAL: 'spec' };
const moveDe = bank('TEXT_BANK_MOVE_NAMES'), moveDescDe = bank('TEXT_BANK_MOVE_DESCRIPTIONS');
const moves = [null];
for (let id = 1; id <= MOVES.id.MOVE_FUSION_BOLT; id++) {
  const key = MOVES.list[id];
  const d = readJson(path.join(BW2, 'res', 'moves', lower(key, 'MOVE_'), 'data.json'));
  // Stärke 1 bei Schadensattacken = im Spiel „variabel“ (Rückkehr, Fußkick, Kraftreserve …) → 0 + varPower
  const varPower = d.category !== 'MOVE_CATEGORY_STATUS' && d.power === 1;
  const chance = Math.max(d.inflicts?.chance || 0, d.flinch_chance || 0, ...(d.stat_changes || []).map(s => s.chance || 0));
  moves.push({
    id,
    key: apiMoveKey.get(id) || lower(key, 'MOVE_').replace(/_/g, '-'),
    de: moveDe[id],
    en: d.name,
    type: typeIndex(d.type),
    cat: CAT[d.category],
    power: varPower ? 0 : d.power,
    ...(varPower ? { varPower: true } : {}),
    acc: d.accuracy > 100 ? 0 : d.accuracy,   // 101 = trifft immer
    pp: d.pp,
    prio: d.priority,
    effect: String(d.effect).replace(/^BATTLE_EFFECT_/, ''),
    chance,
    contact: (d.flags || []).includes('MOVE_FLAG_CONTACT'),
    descDe: cleanText(moveDescDe[id]),
    descEn: cleanText(d.description),
  });
  if (!CAT[d.category]) warn(`Attacke ${id} ${d.name}: Klasse ${d.category} unbekannt`);
  if (!moveDe[id]) warn(`Attacke ${id} ${d.name}: kein deutscher Name`);
}
if (moves.length - 1 !== 559) warn(`${moves.length - 1} Attacken statt 559`);

// ── Fähigkeiten ──────────────────────────────────────────────────────────────
const abilityDe = bank('TEXT_BANK_ABILITY_NAMES'), abilityDescDe = bank('TEXT_BANK_ABILITY_DESCRIPTIONS');
const abilities = [null];
for (let id = 1; id < ABILITIES.list.length; id++) {
  const d = readJson(path.join(BW2, 'res', 'abilities', lower(ABILITIES.list[id], 'ABILITY_') + '.json'));
  abilities.push({
    id,
    key: apiAbilityKey.get(id) || lower(ABILITIES.list[id], 'ABILITY_').replace(/_/g, '-'),
    de: abilityDe[id],
    en: d.name,
    descDe: cleanText(abilityDescDe[id]),
    descEn: cleanText(d.description),
  });
}

// ── Items, Wesen ─────────────────────────────────────────────────────────────
const itemDe = bank('TEXT_BANK_ITEM_NAMES');
const items = [];
for (let id = 0; id <= ITEMS.id.ITEM_LAST; id++) {
  const k = ITEMS.list[id];
  const file = k ? path.join(BW2, 'res', 'items', lower(k, 'ITEM_'), 'data.json') : '';
  const en = file && fs.existsSync(file) ? readJson(file).name : '';
  items.push({ de: itemDe[id] || '', en: id === 0 ? 'None' : en });
}
const natureDe = bank('TEXT_BANK_NATURES');
const natures = NATURES.list.map((k, i) => ({ de: natureDe[i], en: readJson(path.join(BW2, 'res', 'natures', lower(k, 'NATURE_') + '.json')).name }));
if (natures.length !== 25) warn(`${natures.length} Wesen statt 25`);

// ── Pokémon ──────────────────────────────────────────────────────────────────
const STAT_ORDER = ['hp', 'attack', 'defense', 'special_attack', 'special_defense', 'speed'];   // KP, Ang, Vert, SpAng, SpVert, Init
const GENDER = { GENDER_RATIO_MALE_ONLY: 0, GENDER_RATIO_FEMALE_ONLY: 254, GENDER_RATIO_GENDERLESS: 255 };
const EVO = {
  EVO_METHOD_LEVEL: 'level', EVO_METHOD_FRIENDSHIP: 'level_happiness', EVO_METHOD_FRIENDSHIP_DAY: 'level_happiness_day',
  EVO_METHOD_FRIENDSHIP_NIGHT: 'level_happiness_night', EVO_METHOD_TRADE: 'trade', EVO_METHOD_TRADE_WITH_ITEM: 'trade_with_held_item',
  EVO_METHOD_TRADE_WITH_SPECIES: 'trade_with_species', EVO_METHOD_ITEM: 'use_item', EVO_METHOD_ITEM_MALE: 'use_item_male',
  EVO_METHOD_ITEM_FEMALE: 'use_item_female', EVO_METHOD_LEVEL_ATK_GT_DEF: 'level_atk_gt_def',
  EVO_METHOD_LEVEL_ATK_EQ_DEF: 'level_atk_eq_def', EVO_METHOD_LEVEL_ATK_LT_DEF: 'level_atk_lt_def',
  EVO_METHOD_LEVEL_PERSONALITY_LOW: 'level_pid_low', EVO_METHOD_LEVEL_PERSONALITY_HIGH: 'level_pid_high',
  EVO_METHOD_SHEDINJA: 'level_ninjask', EVO_METHOD_SHEDINJA_MADE: 'level_shedinja', EVO_METHOD_BEAUTY: 'level_beauty',
  EVO_METHOD_HELD_ITEM_DAY: 'level_with_held_item_day', EVO_METHOD_HELD_ITEM_NIGHT: 'level_with_held_item_night',
  EVO_METHOD_KNOWS_MOVE: 'level_know_move', EVO_METHOD_SPECIES_IN_PARTY: 'level_species_in_party',
  EVO_METHOD_LEVEL_MALE: 'level_male', EVO_METHOD_LEVEL_FEMALE: 'level_female',
  EVO_METHOD_LEVEL_MAGNETIC_FIELD: 'level_magnetic_field', EVO_METHOD_LEVEL_MOSS_ROCK: 'level_moss_rock',
  EVO_METHOD_LEVEL_ICE_ROCK: 'level_ice_rock',
};

function evolution(e) {
  const out = { to: SPECIES.id[e.species], method: EVO[e.method] || lower(e.method, 'EVO_METHOD_') };
  if (!EVO[e.method]) warn(`Entwicklungsart ${e.method} unbekannt`);
  const p = e.param;
  if (typeof p === 'number') { if (p) out.level = p; }
  else if (p.startsWith('ITEM_')) out.item = ITEMS.id[p];
  else if (p.startsWith('MOVE_')) out.move = MOVES.id[p];
  else if (p.startsWith('SPECIES_')) { if (p !== 'SPECIES_NONE') out.species = SPECIES.id[p]; }
  else warn(`Unbekannter Entwicklungs-Parameter ${p}`);
  // Schönheit und Level teilen sich das Zahlenfeld
  if (out.method === 'level_beauty') { out.beauty = out.level; delete out.level; }
  return out;
}

function speciesEntry(d, name) {
  const gender = typeof d.gender_ratio === 'number' ? d.gender_ratio : GENDER[d.gender_ratio];
  if (gender === undefined) warn(`${name}: Geschlecht ${d.gender_ratio} unbekannt`);
  const ability = (a) => ABILITIES.id[a];
  const hidden = d.hidden_ability && d.hidden_ability !== 'ABILITY_NONE' ? ability(d.hidden_ability) : 0;
  return {
    types: [...new Set(d.types.map(typeIndex))],
    stats: STAT_ORDER.map(k => d.base_stats[k]),
    // gleiche Fähigkeit doppelt nur einmal – so steht es auch in der ROM
    abilities: [...new Set(d.abilities.filter(a => a !== 'ABILITY_NONE').map(ability))],
    ...(hidden ? { hidden } : {}),
    catchRate: d.catch_rate,
    baseExp: d.base_exp,
    evYield: STAT_ORDER.map(k => d.ev_yields[k]),
    gender: gender ?? 127,
    growth: growthIndex(d.growth_rate),
    eggGroups: [...new Set(d.egg_groups.filter(g => g !== 'EGG_GROUP_NONE').map(eggIndex))].filter(i => i >= 0),
    hatchCycles: d.hatch_cycles,
    friendship: d.base_friendship,
    // 50 % · 5 % · 1 % (leere Plätze als 0, damit die Stelle stimmt; hinten abgeschnitten)
    heldItems: trimZeros([d.held_items.common, d.held_items.rare, d.held_items.very_rare].map(i => ITEMS.id[i] || 0)),
    heightDm: d.height,
    weightHg: d.weight,
    learnset: {
      level: d.learnset.by_level.map(([lvl, m]) => [lvl, MOVES.id[m]]),
      tm: (d.learnset.by_tm || []).map(t => machineIndex[t]).filter(i => i !== undefined),
      tutor: (d.learnset.by_tutor || []).map(m => MOVES.id[m]),
      egg: (d.learnset.egg_moves || []).map(m => MOVES.id[m]),
    },
  };
}
function trimZeros(a) { while (a.length && !a[a.length - 1]) a.pop(); return a; }

// Formen in Spiel-Reihenfolge aus PokeAPI (Grundform = form_order 1 → forms[i].game = form_order − 1), nur was es in
// S2/W2 gibt (eingeführt bis Version-Group 14). Arceus „???“ gibt es in Gen 5 nicht mehr. Formen mit eigenen Werten
// stehen bei pokebw2 als <art>/form_<n>.json (n = Form-Nummer im Spiel); der Rest übernimmt die Werte der Grundform.
const defaultPokemon = new Map(pokeapiPokemon.filter(r => r.is_default === '1').map(r => [r.species_id, r]));
const pokemonById = new Map(pokeapiPokemon.map(r => [r.id, r]));
const formsOf = new Map();
for (const f of pokeapiForms) {
  const p = pokemonById.get(f.pokemon_id);
  if (!p || +p.species_id > LAST_SPECIES || +f.introduced_in_version_group_id > VG_B2W2 || f.identifier === 'arceus-unknown') continue;
  (formsOf.get(p.species_id) || formsOf.set(p.species_id, []).get(p.species_id)).push({ f, p });
}
// Weibchen sieht anders aus: pokebw2 hat dafür front_female.png (der Ordner liegt bei einem Teil-Klon nicht vor →
// git ls-tree statt Dateisystem)
const femaleSprites = new Set();
try {
  const { execFileSync } = require('node:child_process');
  const tree = execFileSync('git', ['-C', BW2, 'ls-tree', '-r', '--name-only', 'HEAD', 'res/pokemon'], { encoding: 'utf8', maxBuffer: 64 << 20 });
  for (const m of tree.matchAll(/^res\/pokemon\/([a-z0-9_]+)\/front_female\.png$/gm)) femaleSprites.add(m[1]);
} catch (e) { warn('Weibchen-Sprites: git ls-tree fehlgeschlagen – ' + e.message); }
if (femaleSprites.size < 90) warn(`nur ${femaleSprites.size} Pokémon mit Weibchen-Sprite`);

const speciesDeRom = bank('TEXT_BANK_SPECIES_NAMES'), categoryDeRom = bank('TEXT_BANK_SPECIES_CATEGORIES');
const species = [null];
for (let id = 1; id <= LAST_SPECIES; id++) {
  const folder = lower(SPECIES.list[id], 'SPECIES_');
  const dir = path.join(BW2, 'res', 'pokemon', folder);
  const d = readJson(path.join(dir, 'data.json'));
  const lang = d.pokedex?.languages || {};
  // Deutsche Namen/Kategorien aus der ROM; pokebw2 hat sie nur für 1–493 (Gegenprobe, ♂/♀ dort als Sondercodes)
  const de = speciesDeRom[id];
  const bw2De = (lang.de?.name || '').replace(/⑮/g, '♀').replace(/⑭/g, '♂');
  if (bw2De && bw2De !== de) warn(`${id}: deutscher Name pokebw2 „${bw2De}“ ≠ ROM „${de}“`);
  const entry = {
    id,
    de,
    en: lang.en?.name || d.name,
    categoryDe: categoryDeRom[id] || '',
    categoryEn: (lang.en?.category || d.pokedex?.category || '').replace(/ Pokémon$/, ''),
    ...(femaleSprites.has(folder) ? { femaleSprite: true } : {}),
    ...speciesEntry(d, `${id} ${de}`),
    evolutions: (d.evolutions || []).map(evolution),
  };

  const all = (formsOf.get(String(id)) || []).sort((a, b) => +a.f.form_order - +b.f.form_order);
  const base = all.find(x => x.f.form_order === '1');
  const others = all.filter(x => x !== base);
  if (others.length) {
    entry.formDe = base ? formNamesDe.get(base.f.id) || '' : '';
    entry.formEn = base ? formNamesEn.get(base.f.id) || '' : '';
    entry.forms = others.map(({ f, p }) => {
      const game = +f.form_order - 1;
      const own = path.join(dir, `form_${game}.json`);
      const ownPokemon = p.is_default === '0';       // eigener PokeAPI-Eintrag (Deoxys-Angriff, Kyurem-Weiß …)
      const form = {
        game,
        key: f.form_identifier,
        de: formNamesDe.get(f.id) || f.form_identifier,
        en: formNamesEn.get(f.id) || f.form_identifier,
        sprite: ownPokemon ? p.id : `${id}-${f.form_identifier}`,
        ...(f.is_battle_only === '1' ? { battleOnly: true } : {}),
      };
      if (fs.existsSync(own)) {
        const fd = readJson(own);
        Object.assign(form, speciesEntry(fd, `${id}-${f.form_identifier}`));
        // Formen haben bei pokebw2 keine Entwicklungen und meist dieselbe Größe; eigene Werte stehen trotzdem drin
      } else {
        form.look = true;                             // keine eigenen Werte → Werte der Grundform, evtl. andere Typen
        const t = apiTypes(typesByForm.get(f.id) || (ownPokemon ? typesByPokemon.get(p.id) : null) || []);
        if (t.length && t.join() !== entry.types.join()) form.types = t;
      }
      return form;
    });
    entry.forms.forEach((f, i) => { if (f.game !== i + 1) warn(`Form ${id}-${f.key}: Spiel-Nr. ${f.game} ≠ Position ${i + 1}`); });
  }
  // Formen mit eigenen Werten, die PokeAPI nicht kennt?
  for (let n = 1; fs.existsSync(path.join(dir, `form_${n}.json`)); n++)
    if (!entry.forms || !entry.forms.some(f => f.game === n && !f.look)) warn(`${id} ${de}: form_${n}.json ohne PokeAPI-Form`);
  species.push(entry);
}

// Tausch gegen eine bestimmte Art (Laukaps ↔ Schnuthelm): Das Spiel nennt den Partner nicht (SPECIES_NONE) – es ist
// die jeweils andere Art mit dieser Entwicklungsart
{
  const traders = species.filter(s => s && s.evolutions.some(e => e.method === 'trade_with_species'));
  if (traders.length === 2)
    for (const [a, b] of [[traders[0], traders[1]], [traders[1], traders[0]]])
      for (const e of a.evolutions) if (e.method === 'trade_with_species' && !e.species) e.species = b.id;
  else if (traders.length) warn(`Tausch gegen Art: ${traders.length} Arten statt 2 – Partner bleibt offen`);
}

// Gegenprobe mit Platin: Basiswerte und Typen der Pokémon 1–493 sind in Gen 4 und 5 gleich (Gen 6 hat erst geändert).
// Ausnahme Typen: Fluch-„???“ gibt es nicht mehr; Werte von Formen werden nicht verglichen.
let ptSame = 0;
for (let id = 1; id <= 493; id++) {
  const a = species[id], b = PT.species[id];
  if (a.stats.join() !== b.stats.join()) warn(`${id} ${a.de}: Werte S2/W2 ${a.stats} ≠ Platin ${b.stats}`);
  else if (a.types.join() !== b.types.join()) warn(`${id} ${a.de}: Typen S2/W2 ${a.types} ≠ Platin ${b.types}`);
  else ptSame++;
}

// ── Orte (Fangort-Nummern) ───────────────────────────────────────────────────
// Fang-/Ei-Orte im Pokémon-Datensatz (pokebw2 src/pml/pml_met_data.c): 0–153 Einall (TEXT_BANK_PLACE_NAMES = Ortsnamen
// der Zonen), 30001–30015 besondere (Link-Tausch …), 40001–40109 Ereignisse, 60001–60003 ferne Orte. Die drei Banken
// liegen direkt hinter den Ortsnamen (PLACE_FILE_UNOVA 0x6d, EVENT 0x6e, EXTERNAL 0x6f, SPECIAL 0x70).
const placeBank = TEXT_BANKS.TEXT_BANK_PLACE_NAMES;
if (placeBank !== 0x6d) warn(`TEXT_BANK_PLACE_NAMES = ${placeBank}, erwartet 0x6d (pml_met_data.h PLACE_FILE_UNOVA)`);
const bankByNumber = (n) => decodeBank(textArchive[n]);
const placeDe = bankByNumber(0x6d);
const placeEn = PLACES.list.map(k => {
  const file = k && path.join(BW2, 'res', 'field', 'places', lower(k, 'PLACE_') + '.json');
  return file && fs.existsSync(file) ? readJson(file).name : '';
});
// Platzhalter ohne echten Namen (Befehle wie „<Name> von <Name>“, „－“) → leer
const clean = (s) => /[\u0000-\u001f{]/.test(s || '') || (s || '').startsWith('－') ? '' : (s || '');
const metLocations = {
  '0': placeDe.map((de, i) => ({ de: clean(de), en: clean(placeEn[i]) })),
  '30001': bankByNumber(0x70).map(de => ({ de: clean(de), en: '' })),
  '40001': bankByNumber(0x6e).map(de => ({ de: clean(de), en: '' })),
  '60001': bankByNumber(0x6f).map(de => ({ de: clean(de), en: '' })),
};
for (const [b, n] of [['0', 154], ['30001', 15], ['40001', 109], ['60001', 3]])
  if (metLocations[b].length < n) warn(`Fangorte ${b}: ${metLocations[b].length} Namen, erwartet ≥ ${n}`);

// ── Wilde Pokémon (pokebw2 res/field/encounters) ─────────────────────────────
// Jede Begegnungstabelle gehört zu den Zonen, die sie nennen; der Ort ist der Ortsname dieser Zonen (= Fangort-Nummer).
// Methoden: grass, darkGrass (dunkles Gras, Doppelkämpfe), shakingGrass (raschelndes Gras), surf, surfRipple (Wasser
// mit Blasen), superRod, superRodRipple. Plätze wie im Spiel gewichtet (Gras 12 Plätze, Wasser 5 Plätze).
// Editionen: unterscheiden sich die Einträge, bekommt jeder ein „v“ (black2/white2) – die App behält beim Laden nur die
// der geladenen Edition. Jahreszeiten: Tabellen ohne „all_year“ bekommen „s“ (spring … winter), wenn sich der Eintrag
// über das Jahr ändert.
const GRASS_WEIGHTS = [20, 20, 10, 10, 10, 10, 5, 5, 4, 4, 1, 1];
const WATER_WEIGHTS = [60, 30, 5, 4, 1];
const METHODS = [
  ['grass', 'grass', GRASS_WEIGHTS], ['dark_grass', 'darkGrass', GRASS_WEIGHTS], ['shaking_grass', 'shakingGrass', GRASS_WEIGHTS],
  ['surf', 'surf', WATER_WEIGHTS], ['rippling_surf', 'surfRipple', WATER_WEIGHTS],
  ['fishing', 'superRod', WATER_WEIGHTS], ['rippling_fishing', 'superRodRipple', WATER_WEIGHTS],
];
const VERSIONS = ['black2', 'white2'];
const SEASONS = ['spring', 'summer', 'autumn', 'winter'];
const hubKarte = readJson(path.join(HUB, 'Karte', 'unova-b2w2.json'));
const hubType = new Map(hubKarte.locations.map(l => [l.de, l.type]));

const placesOfTable = new Map();   // Tabellen-Nr. → Ort-Nummern
for (let z = 0; z < ZONES.list.length; z++) {
  const k = ZONES.list[z];
  if (!k) continue;
  const file = path.join(BW2, 'res', 'field', 'zones', lower(k, 'ZONE_') + '.json');
  if (!fs.existsSync(file)) { warn(`Zone ${k}: Datei fehlt`); continue; }
  const zone = readJson(file);
  if (!zone.encounters || zone.encounters === 'ENCOUNTERS_NONE') continue;
  const t = ENCOUNTERS.id[zone.encounters], place = PLACES.id[zone.place];
  if (t === undefined || place === undefined) { warn(`Zone ${k}: ${zone.encounters} / ${zone.place} unbekannt`); continue; }
  const list = placesOfTable.get(t) || placesOfTable.set(t, []).get(t);
  if (!list.includes(place)) list.push(place);
}

// Zonen (Karten) mit Ortsname: Nummer = Zone im Spiel (GameData PlayerState.zoneId, BattleSetup), `loc` = Ort-Nummer
// wie im Fangort-Feld (places.txt = Textbank 0x6d), `wild` = Zone hat eine Begegnungstabelle. Für „Nico · 1 Orden ·
// Route 20“ und den Ort eines Todes (S2/W2 Phase 5). Ortsart gibt es in den Zonen nicht (map_type ist etwas anderes).
const maps = ZONES.list.map((k) => {
  if (!k) return { key: '', loc: 0, type: 'none', wild: false };
  const file = path.join(BW2, 'res', 'field', 'zones', lower(k, 'ZONE_') + '.json');
  const zone = fs.existsSync(file) ? readJson(file) : {};
  const place = PLACES.id[zone.place];
  if (place === undefined) warn(`Zone ${k}: Ort ${zone.place} unbekannt`);
  return { key: lower(k, 'ZONE_'), loc: place || 0, type: 'none',
    wild: !!zone.encounters && zone.encounters !== 'ENCOUNTERS_NONE' };
});
if (maps[446]?.key !== 'route_20' || maps[448]?.key !== 'virbank_city' || maps[454]?.key !== 'virbank_city_pokemon_center')
  warn('Zonen: Route 20 / Vapydro City / Pokémon-Center nicht an Nr. 446 / 448 / 454 (Nicos Dumps, CLAUDE.md 8.5)');

// Orte für die Erstbegegnung (Begegnungen S2/W2 Phase 3, Regeln CLAUDE.md 10.1) – wie bei Platin `routes` (Orte mit
// wilden Pokémon) und `placeAnchors` (Orte ohne, mit `after` = Index des Orts davor), Fangort-Nummern je Name
// zusammengefasst (manche Orte gibt es im Spiel zweimal, z. B. Siegesstraße 40/134). Die Hub-Liste „schwarz2-weiss2“
// passt nicht (sortiert wie S/W, es fehlen Orte) → eigene Reihenfolge (Nico 15.12.2026), Namen wie im Spiel:
// Hauptweg nach dem Walkthrough von thonky.com (Teile 1–53), kurze Abstecher dort, wo sie abzweigen; die großen
// Nebengebiete (Himmelspfeilbrücke → Ewigenwald …, Wendelberg → Nevaio City …) und alles nach der Liga dahinter. Die
// Reihenfolge ist nur für die Anzeige (Seite „Begegnungen“: davor · hier · danach) – für die Regeln zählt sie nicht.
const ROUTE_ORDER = [
  // Hauptweg
  'Eventura City', 'Route 19', 'Dausing', 'Route 20', 'Dausing-Hof', 'Vapydro City', 'Vapydro-Werke', 'Pokéwood',
  'Stratos City', 'Stratos-Kanalisation', 'Route 4', 'Wüstenresort', 'Alter Palast', 'Einklangspassage', 'Rayono City',
  'Route 16', 'Hain der Täuschung', 'Bizarro-Haus', 'Route 5', 'Marea-Zugbrücke', 'Marea City', 'Alter Fluchtweg',
  'Route 6', 'Panaero-Höhle', 'Turner-Pfad', 'Elektrolithhöhle', 'Panaero City', 'Route 7', 'Turm des Himmels',
  'Monsentiero', 'Janusberg', 'Ondula', 'Bucht von Ondula', 'Route 13', 'Tessera', 'Route 12', 'Dorfbrücke',
  'Route 11', 'Twindrake City', 'Route 9', 'Abidaya City', 'Route 22', 'Route 21', 'Strandgrotte', 'Plasma-Fregatte',
  'Riesengrotte', 'Route 23', 'Siegesstraße', 'Pokémon Liga',
  // Nebengebiete
  'Himmelspfeilbrücke', 'Ewigenwald', 'Septerna City', 'Route 3', 'Grundwassersenke', 'Orion City', 'Traumbrache',
  'Route 2', 'Gavina', 'Route 1', 'Avenitia', 'Route 17', 'Route 18', 'P2-Labor',
  'Wendelberg', 'Nevaio City', 'Drachenstiege', 'Moor von Nevaio', 'Route 8',
  // Nach der Liga
  'Route 15', 'Weißer Wald', 'Schwarze Stadt', 'Route 14', 'Schrein der Ernte', 'Kammer der Weisung', 'Wunderbrücke',
  'Naturschutzgebiet', 'Unterirdische Ruine', 'Steingipfelkammer', 'Eisbergkammer', 'Eisenkammer',
];
const routes = [], placeAnchors = [];
{
  const wildLocs = new Set(maps.filter(m => m.wild && m.loc).map(m => m.loc));
  const locsOf = {};   // Name → Fangort-Nummern
  metLocations['0'].forEach((e, i) => { if (e && e.de) (locsOf[e.de] = locsOf[e.de] || []).push(i); });
  for (const name of ROUTE_ORDER) {
    const locs = locsOf[name];
    if (!locs) { warn(`Ortsliste: ${name} gibt es im Spiel nicht`); continue; }
    if (locs.some(l => wildLocs.has(l))) routes.push({ name, locs });
    else placeAnchors.push({ name, locs, after: routes.length - 1 });
  }
  for (const l of wildLocs)
    if (!routes.some(r => r.locs.includes(l))) warn(`Ortsliste: Fangort ${l} (${metLocations['0'][l].de}) hat wilde Pokémon, fehlt aber`);
  if (new Set(ROUTE_ORDER).size !== ROUTE_ORDER.length) warn('Ortsliste: ein Name steht doppelt');
}

function aggregate(slots, weights) {
  const result = new Map();
  (slots || []).forEach((slot, index) => {
    const id = SPECIES.id[slot[0]];
    if (!id || id > LAST_SPECIES) { if (slot[0] !== 'SPECIES_NONE') warn(`Begegnung: ${slot[0]} unbekannt`); return; }
    const old = result.get(id) || { id, p: 0, min: slot[1], max: slot[2] };
    old.p += weights[index] || 0;
    old.min = Math.min(old.min, slot[1]);
    old.max = Math.max(old.max, slot[2]);
    result.set(id, old);
  });
  return result;
}
const forVersion = (value, v) => (value && !Array.isArray(value) ? value[v] : value) || [];

const locations = [];
const locIndex = new Map();   // deutscher Ortsname → Index in locations (Siegesstraße hat zwei Ortsnummern)
let wildCount = 0;
const tablesUsed = new Set();
for (let t = 0; t < ENCOUNTERS.list.length; t++) {
  const name = ENCOUNTERS.list[t];
  if (!name) continue;
  const file = path.join(BW2, 'res', 'field', 'encounters', lower(name, 'ENCOUNTERS_') + '.json');
  if (!fs.existsSync(file)) { warn(`Begegnungstabelle ${name}: Datei fehlt`); continue; }
  const table = readJson(file);
  const places = placesOfTable.get(t) || [];
  if (!places.length) { warn(`Begegnungstabelle ${name}: keine Zone benutzt sie`); continue; }
  tablesUsed.add(t);
  const seasons = table.all_year ? [['', table.all_year]] : SEASONS.map(s => [s, table[s]]);
  for (const place of places) {
    const de = metLocations['0'][place].de, en = metLocations['0'][place].en;
    if (!locIndex.has(de)) {
      locIndex.set(de, locations.length);
      locations.push({ de, en, type: /^Route \d+$/.test(de) ? 'route' : hubType.get(de) || 'place', locs: [] });
    }
    const l = locIndex.get(de);
    if (!locations[l].locs.includes(place)) locations[l].locs.push(place);
    for (const [src, m, weights] of METHODS) {
      // je Pokémon: Ergebnis je (Jahreszeit, Edition) als Text → gleiche zusammenfassen
      const per = new Map();   // Art → Map("s|v" → Eintrag)
      for (const [s, data] of seasons)
        for (const v of VERSIONS)
          for (const e of aggregate(forVersion(data?.[src], v), weights).values())
            (per.get(e.id) || per.set(e.id, new Map()).get(e.id)).set(`${s}|${v}`, e);
      for (const [id, byKey] of per) {
        const sig = (e) => e ? `${e.p}/${e.min}/${e.max}` : '-';
        const seasonKeys = seasons.map(([s]) => s);
        // Gleich in beiden Editionen? Gleich über das Jahr?
        const sameVersions = seasonKeys.every(s => sig(byKey.get(`${s}|black2`)) === sig(byKey.get(`${s}|white2`)));
        const sameSeasons = seasonKeys.every(s => VERSIONS.every(v => sig(byKey.get(`${s}|${v}`)) === sig(byKey.get(`${seasonKeys[0]}|${v}`))));
        for (const v of sameVersions ? [''] : VERSIONS)
          for (const s of sameSeasons ? [seasonKeys[0]] : seasonKeys) {
            const e = byKey.get(`${s}|${v || 'black2'}`);
            if (!e) continue;
            const entry = { l, a: '', t, m, p: e.p, min: e.min, max: e.max };
            if (v) entry.v = v;
            if (s && !sameSeasons) entry.s = s;
            (species[id].wild ||= []).push(entry);
            wildCount++;
          }
      }
    }
    for (const [s, data] of seasons)
      for (const k of Object.keys(data || {}))
        if (k !== 'rates' && !METHODS.some(([src]) => src === k)) warn(`Begegnungstabelle ${name} ${s}: unbekannte Methode ${k}`);
  }
}

// Reihenfolge: Routen nach Nummer, dann die übrigen Orte nach Ortsnummer (Städte, dann Höhlen/Gebiete)
{
  const rank = (l) => /^Route (\d+)$/.test(l.de) ? Number(l.de.slice(6)) : 1000 + l.locs[0];
  const order = locations.map((l, i) => i).sort((a, b) => rank(locations[a]) - rank(locations[b]));
  const newIndex = new Map(order.map((old, i) => [old, i]));
  const sorted = order.map(i => locations[i]);
  locations.length = 0;
  locations.push(...sorted);
  for (const s of species) if (s && s.wild) {
    for (const w of s.wild) w.l = newIndex.get(w.l);
    s.wild.sort((a, b) => a.l - b.l || a.t - b.t);   // stabil: Methoden/Editionen/Jahreszeiten bleiben in ihrer Reihenfolge
  }
}
for (const m of moves) if (m && m.descDe.includes('{}')) warn(`Attacke ${m.id}: Beschreibung mit Platzhalter`);
for (const a of abilities) if (a && a.descDe.includes('{}')) warn(`Fähigkeit ${a.id}: Beschreibung mit Platzhalter`);

// ── Level-Caps (Hub Duo/level-caps.js „schwarz2-weiss2“), deutsche Namen aus der ROM (Trainernamen) ───────────────
// Nächster Cap im Spiel = Eintrag Nr. „Anzahl Orden“ (die Arenen in S2/W2 sind fest in dieser Reihenfolge).
// Reihenfolge und Typen vom Hub; der Wert selbst = Höchstlevel des Kampfs im Spiel (unten bei den Story-Kämpfen ersetzt).
const capCtx = { document: { addEventListener() {}, getElementById() { return null; } }, window: {},
  localStorage: { getItem() { return null; }, setItem() {} } };
vm.createContext(capCtx);
vm.runInContext(fs.readFileSync(path.join(HUB, 'Duo', 'level-caps.js'), 'utf8') + '\nthis.LEVEL_CAPS = LEVEL_CAPS;', capCtx);
const trainerNames = bank('TEXT_BANK_TRAINER_NAMES');
const levelCaps = capCtx.LEVEL_CAPS['schwarz2-weiss2'].entries.map((e, i) => {
  const champion = /^Champion /.test(e.name);
  const en = e.name.replace(/^Champion /, '');
  const k = champion ? `TRAINER_CHAMPION_${en.toUpperCase()}` : e.isE4 ? `TRAINER_ELITE_FOUR_${en.toUpperCase()}` : `TRAINER_LEADER_${en.toUpperCase()}`;
  const de = trainerNames[TRAINERS.id[k]];
  if (!de) warn(`Level-Cap ${i} ${e.name}: Trainer ${k} nicht gefunden`);
  return { cap: e.cap, de: de ? (champion ? 'Champion ' : '') + de : e.name, en: e.name, type: e.type || '', final: !!e.isE4 };
});
if (levelCaps.length !== 13) warn(`${levelCaps.length} Level-Caps statt 13`);

// ── Story-Kämpfe (Run-Seite, S2/W2 Phase 6) ──────────────────────────────────────────────────────────────────────
// Auswahl und Reihenfolge von Hand (wie Hub Bosse/bosses.json „story“ bei Platin): Rivale, Achromas, Violaceus,
// Schatten-Triade, G-Cis, Arenen, Top Vier, Champion – keine Rüpel, nichts aus dem Nachspiel. Reihenfolge aus den
// pokebw2-Skripten (res/field/scripts; Achtung: „VMJumpIf CMP_STACK“ springt, wenn die Bedingung NICHT gilt –
// script_command_vm.c): Ranch-Kampf vor Cheren (Lv 8), Achromas Route 4 nach Burgh (Burghs Sieg setzt die
// Begegnung in Stratos City), Rivale in Ondula nach Panaero, Violaceus in Tessera (Lv 44), Lysander; sein Sieg
// schickt einen zu Lysanders Haus → Fregatte vereist Twindrake City → drei Rüpel, Violaceus (macht die
// Schatten-Triade sichtbar), Schatten-Triade (erst danach lässt der Schwarzgurt in der Strandgrotte durch → Abidaya
// City), Marlon, Riesengrotte (Fregatte: Achromas, G-Cis), Siegesstraße, Liga. Alles Weitere generiert und geprüft:
//  - trainers = alle Varianten des Kampfs (Rivale je Starter, Arenen/Liga je Schwierigkeit – Rückkämpfe nicht);
//    Mehrfachkampf (Partner Rivale): die Gegner aus demselben Aufruf kommen dazu (ids, Höchstlevel)
//  - Ort = Ortsname der Zone, deren Skript den Kampf startet; Orden-Bit = TrainerCardAddBadge im selben Skript
//  - Namen und Klassen deutsch aus der ROM, englisch aus pokebw2
//  - „geschafft“: Arenen über den Orden, Top Vier über die Liga-Flags (das Spiel löscht sie beim Betreten der Liga,
//    nach einer Niederlage geht es wieder bei der ersten los – wie Platin), Champion über „Spiel durchgespielt“,
//    erster Rivale = Team vorhanden (Kampf direkt nach der Starter-Wahl). Alle anderen über die Zustands-Variable
//    des Orts (wie Platin, CLAUDE.md 8.4): Das Kampf-Skript setzt sie nur nach dem Sieg (eine Niederlage endet in
//    CallTrainerLose → VM_Halt) auf „min“, alle anderen Schreibstellen setzen kleinere Werte (unten geprüft).
//    Twindrake City zählt nach oben: Lysanders Haus 1, Vereisung 2, je Rüpel +1 (Violaceus erscheint ab 5),
//    Violaceus +1 → 6.
//  - sprite = Trainer-Bild bei Pokémon Showdown (Gen-5-Kampfbilder, 80 × 80 wie die Hub-Bilder von Platin)
const TRAINER_CLASSES = enumList('trainer_classes.txt');
const FLAGS = enumList('flags.txt');
const VARS = enumList('vars.txt');
const classNamesDe = bank('TEXT_BANK_TRAINER_CLASS_NAMES');
const STORY = [
  { key: 'RIVAL_ASPERTIA_CITY', t: ['TRAINER_RIVAL', 'TRAINER_RIVAL_2', 'TRAINER_RIVAL_3'], done: 'party', sprite: 'hugh' },
  { key: 'RIVAL_FLOCCESY_RANCH', t: ['TRAINER_RIVAL_4', 'TRAINER_RIVAL_5', 'TRAINER_RIVAL_6'],
    done: { v: 'EVENT_WORK_FLOCCESY_RANCH_2_RIVAL_HERDIER_STATE', min: 1 }, sprite: 'hugh' },
  { key: 'LEADER_CHEREN', t: ['TRAINER_LEADER_CHEREN', 'TRAINER_LEADER_CHEREN_2'], sprite: 'cheren-gen5bw2' },
  { key: 'LEADER_ROXIE', t: ['TRAINER_LEADER_ROXIE', 'TRAINER_LEADER_ROXIE_2'], sprite: 'roxie' },
  { key: 'LEADER_BURGH', t: ['TRAINER_LEADER_BURGH', 'TRAINER_LEADER_BURGH_2'], sprite: 'burgh' },
  { key: 'COLRESS_ROUTE_4', t: ['TRAINER_COLRESS'], done: { v: 'EVENT_WORK_ROUTE_4_COLRESS_STATE', min: 3 }, sprite: 'colress' },
  { key: 'LEADER_ELESA', t: ['TRAINER_LEADER_ELESA', 'TRAINER_LEADER_ELESA_2'], sprite: 'elesa-gen5bw2' },
  { key: 'LEADER_CLAY', t: ['TRAINER_LEADER_CLAY', 'TRAINER_LEADER_CLAY_2'], sprite: 'clay' },
  { key: 'LEADER_SKYLA', t: ['TRAINER_LEADER_SKYLA', 'TRAINER_LEADER_SKYLA_2'], sprite: 'skyla' },
  { key: 'RIVAL_UNDELLA_TOWN', t: ['TRAINER_RIVAL_10', 'TRAINER_RIVAL_11', 'TRAINER_RIVAL_12'],
    done: { v: 'EVENT_WORK_UNDELLA_TOWN_RIVAL_BATTLE_STATE', min: 1 }, sprite: 'hugh' },
  { key: 'ZINZOLIN_LACUNOSA_TOWN', t: ['TRAINER_TEAM_PLASMA_ZINZOLIN_4'],
    done: { v: 'EVENT_WORK_LACUNOSA_TOWN_ZINZOLIN_CHALLENGE_STATE', min: 3 }, sprite: 'zinzolin' },
  { key: 'LEADER_DRAYDEN', t: ['TRAINER_LEADER_DRAYDEN', 'TRAINER_LEADER_DRAYDEN_2'], sprite: 'drayden' },
  { key: 'ZINZOLIN_OPELUCID_CITY', t: ['TRAINER_TEAM_PLASMA_ZINZOLIN_3'],
    done: { v: 'EVENT_WORK_OPELUCID_CITY_ICE_WORLD_CUTSCENE_STATE', min: 6 }, sprite: 'zinzolin' },
  { key: 'SHADOW_OPELUCID_CITY', t: ['TRAINER_TEAM_PLASMA_SHADOW_4'],
    done: { v: 'EVENT_WORK_OPELUCID_CITY_SHADOW_TRIAD_BATTLE_STATE', min: 2 }, sprite: 'shadowtriad' },
  { key: 'LEADER_MARLON', t: ['TRAINER_LEADER_MARLON', 'TRAINER_LEADER_MARLON_2'], sprite: 'marlon' },
  { key: 'COLRESS_PLASMA_FRIGATE', t: ['TRAINER_TEAM_PLASMA_COLRESS'],
    done: { v: 'EVENT_WORK_PLASMA_FRIGATE_4_COLRESS_BATTLE_STATE', min: 3 }, sprite: 'colress' },
  { key: 'GHETSIS_GIANT_CHASM', t: ['TRAINER_TEAM_PLASMA_GHETSIS'],
    done: { v: 'EVENT_WORK_GIANT_CHASM_GHETSIS_KYUREM_STATE', min: 4 }, sprite: 'ghetsis' },
  { key: 'RIVAL_VICTORY_ROAD', t: ['TRAINER_RIVAL_16', 'TRAINER_RIVAL_17', 'TRAINER_RIVAL_18'],
    done: { v: 'EVENT_WORK_VICTORY_ROAD_16_RIVAL_BATTLE_STATE', min: 1 }, sprite: 'hugh' },
  { key: 'ELITE_FOUR_SHAUNTAL', t: ['TRAINER_ELITE_FOUR_SHAUNTAL', 'TRAINER_ELITE_FOUR_SHAUNTAL_3'],
    done: 'EVENT_FLAG_POKEMON_LEAGUE_BEAT_SHAUNTAL', sprite: 'shauntal' },
  { key: 'ELITE_FOUR_GRIMSLEY', t: ['TRAINER_ELITE_FOUR_GRIMSLEY', 'TRAINER_ELITE_FOUR_GRIMSLEY_3'],
    done: 'EVENT_FLAG_POKEMON_LEAGUE_BEAT_GRIMSLEY', sprite: 'grimsley' },
  { key: 'ELITE_FOUR_CAITLIN', t: ['TRAINER_ELITE_FOUR_CAITLIN', 'TRAINER_ELITE_FOUR_CAITLIN_3'],
    done: 'EVENT_FLAG_POKEMON_LEAGUE_BEAT_CAITLIN', sprite: 'caitlin' },
  { key: 'ELITE_FOUR_MARSHAL', t: ['TRAINER_ELITE_FOUR_MARSHAL', 'TRAINER_ELITE_FOUR_MARSHAL_3'],
    done: 'EVENT_FLAG_POKEMON_LEAGUE_BEAT_MARSHAL', sprite: 'marshal' },
  { key: 'CHAMPION_IRIS', t: ['TRAINER_CHAMPION_IRIS', 'TRAINER_CHAMPION_IRIS_3'], done: 'EVENT_FLAG_GAME_CLEARED',
    sprite: 'iris-gen5bw2' },
];
// Flags/Variablen, die der Kern fest kennt (core/save_b2w2.h): „Spiel durchgespielt“
if (FLAGS.id.EVENT_FLAG_GAME_CLEARED !== 0x960)
  warn(`flags.txt: EVENT_FLAG_GAME_CLEARED = ${FLAGS.id.EVENT_FLAG_GAME_CLEARED}, erwartet 0x960 (core/save_b2w2.h)`);

// Alle Kämpfe aus den Skripten: Trainer → [{ script, foes (Gegner desselben Aufrufs) }], Skript → Orden
const trainerConst = (a) => /^\d+$/.test(a) ? TRAINERS.list[Number(a)] : a;
const battleCalls = new Map(), badgeOfScript = new Map();
const varWrites = new Map();   // EVENT_WORK_… → [{ script, op, args }] – alle Befehle außer Lesen/Vergleichen
const scriptDir = path.join(BW2, 'res', 'field', 'scripts');
if (!fs.existsSync(scriptDir)) throw new Error('pokebw2 res/field/scripts fehlt (sparse-checkout, tools/pokehub/README.md)');
for (const file of fs.readdirSync(scriptDir).filter(f => f.endsWith('.s'))) {
  const script = file.slice(0, -2);
  for (const l of fs.readFileSync(path.join(scriptDir, file), 'utf8').split(/\r?\n/)) {
    let m = l.match(/^\s*CallTrainerBattle\s+(\w+)/);
    if (m) { const k = trainerConst(m[1]); (battleCalls.get(k) || battleCalls.set(k, []).get(k)).push({ script, foes: [k] }); }
    m = l.match(/^\s*CallTrainerMultiBattle\s+(\w+),\s*(\w+),\s*(\w+)/);
    if (m) {
      const foes = [trainerConst(m[2]), trainerConst(m[3])];   // erstes Argument = Partner an der Seite des Spielers
      for (const k of foes) (battleCalls.get(k) || battleCalls.set(k, []).get(k)).push({ script, foes, partner: trainerConst(m[1]) });
    }
    m = l.match(/^\s*TrainerCardAddBadge\s+(\d+)/);
    if (m) (badgeOfScript.get(script) || badgeOfScript.set(script, new Set()).get(script)).add(Number(m[1]));
    m = l.match(/^\s*(\w+)\s+(.*\bEVENT_WORK_\w+.*)$/);
    if (m && !/^(VMStackPush|WorkCmpConst|WorkCmp|MapScriptCondition)$/.test(m[1])) {
      const args = m[2].split(/\s*,\s*/);
      for (const v of new Set(args.filter(a => /^EVENT_WORK_\w+$/.test(a))))
        (varWrites.get(v) || varWrites.set(v, []).get(v)).push({ script, op: m[1], args });
    }
  }
}
// Skript → Ort (Ortsname der Zonen, die es benutzen)
const placeOfScript = new Map();
for (const k of ZONES.list) {
  if (!k) continue;
  const file = path.join(BW2, 'res', 'field', 'zones', lower(k, 'ZONE_') + '.json');
  if (!fs.existsSync(file)) continue;
  const zone = readJson(file);
  if (!zone.scripts || !zone.scripts.startsWith('SCRIPTS_')) continue;
  const s = lower(zone.scripts, 'SCRIPTS_'), place = PLACES.id[zone.place];
  if (place === undefined) continue;
  (placeOfScript.get(s) || placeOfScript.set(s, new Set()).get(s)).add(place);
}
const trainerFile = (k) => {
  const file = path.join(BW2, 'res', 'trainers', 'data', lower(k, 'TRAINER_') + '.json');
  if (!fs.existsSync(file)) throw new Error(`Trainer ${k}: ${file} fehlt`);
  return readJson(file);
};
const trainerNamesDe = trainerNames;
// Den Rivalen benennt man im Spiel selbst (Spielstand) – Platzhalter ist sein Vorschlagsname aus dem Spielstart
// (Text nach „wie er heißt?“), Klasse wie bei Platin „Rivale“. ⒆⒇ = „PKMN“ in der Gen-5-Schrift.
const gameStart = bank('TEXT_BANK_GAME_START');
const rivalDefault = gameStart[25];
if (!/^[A-ZÄÖÜ][a-zäöüß]+$/.test(rivalDefault || '') || !/heißt/.test(gameStart[24] || ''))
  warn(`Vorschlagsname des Rivalen nicht gefunden (TEXT_BANK_GAME_START 25 = ${JSON.stringify(rivalDefault)})`);
const pkmn = (s) => (s || '').replace('⒆⒇', 'Pokémon');
const caps = [];   // Level-Caps, die vom Hub abweichen (Wert aus dem Spiel genommen)
const fights = STORY.map(s => {
  const main = trainerFile(s.t[0]);
  const ids = [], aces = [], scripts = new Set();
  let partner = '';
  for (const k of s.t) {
    if (TRAINERS.id[k] === undefined) { warn(`Kampf ${s.key}: ${k} nicht in trainers.txt`); continue; }
    const calls = battleCalls.get(k) || [];
    if (!calls.length) warn(`Kampf ${s.key}: ${k} wird in keinem Skript gerufen`);
    let ace = 0;
    for (const c of calls) {
      scripts.add(c.script);
      if (c.partner) partner = c.partner;
      for (const f of c.foes) {
        if (!ids.includes(TRAINERS.id[f])) ids.push(TRAINERS.id[f]);
        ace = Math.max(ace, ...trainerFile(f).party.map(p => p.level));
      }
    }
    if (trainerFile(k).class !== main.class) warn(`Kampf ${s.key}: ${k} hat eine andere Klasse als ${s.t[0]}`);
    aces.push(ace);
  }
  if (new Set(aces).size > 1) warn(`Kampf ${s.key}: Höchstlevel je Variante verschieden (${aces.join('/')}) – nehme das höchste`);
  const places = new Set([...scripts].flatMap(sc => [...(placeOfScript.get(sc) || [])]));
  if (places.size !== 1) warn(`Kampf ${s.key}: ${places.size} Orte (${[...scripts].join(', ')})`);
  const loc = [...places][0] || 0;
  const cls = lower(main.class, 'TRAINER_CLASS_').toUpperCase();
  const classId = TRAINER_CLASSES.id[main.class];
  const clsFile = path.join(BW2, 'res', 'trainers', 'classes', lower(main.class, 'TRAINER_CLASS_') + '.json');
  const rival = cls === 'PKMN_TRAINER_RIVAL';
  const out = {
    key: s.key, cls,
    kind: rival ? { de: 'Rivale', en: 'Rival' }
      : { de: pkmn(classNamesDe[classId]), en: pkmn(fs.existsSync(clsFile) ? readJson(clsFile).name : '') },
    name: rival ? { de: rivalDefault, en: 'Hugh' } : { de: trainerNamesDe[TRAINERS.id[s.t[0]]] || main.name, en: main.name },
    place: { de: metLocations['0'][loc]?.de || '', en: metLocations['0'][loc]?.en || '' },
    rival,
    ids, ace: Math.max(...aces), cap: -1, badge: -1, sprite: s.sprite,
  };
  // Mehrfachkampf mit Partner (bisher nur der Rivale) – die Seite schreibt „mit <Name>“
  if (partner) {
    if (!/^TRAINER_RIVAL/.test(partner)) warn(`Kampf ${s.key}: Partner ${partner} ist nicht der Rivale`);
    out.partnerRival = true;
  }
  if (!out.kind.de) warn(`Kampf ${s.key}: Klasse ${main.class} ohne deutschen Namen`);
  if (/^(LEADER|ELITE_FOUR|CHAMPION)/.test(cls)) {
    const capNo = levelCaps.findIndex(c => c.en.replace(/^Champion /, '') === main.name);
    if (capNo < 0) warn(`Kampf ${s.key}: kein Level-Cap für ${main.name}`);
    else {
      out.cap = capNo;
      // Cap = Höchstlevel im Spiel (Nico 14.12.2026: „nimm das, was tatsächlich im Spiel so ist“ – der Hub hat für die
      // Top Vier 56, im Spiel ist das Ass Lv 58). Abweichungen vom Hub nur melden.
      if (levelCaps[capNo].cap !== out.ace) {
        caps.push(`${levelCaps[capNo].de} ${levelCaps[capNo].cap} → ${out.ace}`);
        levelCaps[capNo].cap = out.ace;
      }
    }
  }
  if (cls.startsWith('LEADER_')) {
    const bits = new Set([...scripts].flatMap(sc => [...(badgeOfScript.get(sc) || [])]));
    if (bits.size !== 1) warn(`Kampf ${s.key}: ${bits.size} Orden im Skript (${[...scripts].join(', ')})`);
    out.badge = [...bits][0] ?? -1;
  }
  if (out.badge >= 0) out.done = { kind: 'badge', id: out.badge };
  else if (s.done === 'party') out.done = { kind: 'party' };
  else if (s.done?.v) {
    // Zustands-Variable: nur WorkSetConst/WorkAdd; Werte ≥ min (und Hochzählen) nur im Skript, das den Kampf startet
    const { v, min } = s.done;
    if (!(v in VARS.id)) warn(`Kampf ${s.key}: ${v} nicht in vars.txt`);
    out.done = { kind: 'var', id: VARS.id[v], min };
    const w = varWrites.get(v) || [];
    const own = (x) => scripts.has(x.script) && (x.op === 'WorkAdd' || (x.op === 'WorkSetConst' && Number(x.args[1]) >= min));
    if (!w.some(own)) warn(`Kampf ${s.key}: ${v} wird im Kampf-Skript nie auf ≥ ${min} gesetzt`);
    for (const x of w)
      if (!(x.op === 'WorkSetConst' && x.args[0] === v && Number(x.args[1]) < min) && !(own(x) && x.args[0] === v))
        warn(`Kampf ${s.key}: ${v} – ${x.op} ${x.args.join(', ')} in ${x.script}`);
  } else if (s.done) {
    if (!(s.done in FLAGS.id)) warn(`Kampf ${s.key}: ${s.done} nicht in flags.txt`);
    out.done = { kind: 'flag', id: FLAGS.id[s.done] };
  } else out.done = { kind: 'none' };
  return out;
});
{
  const gyms = fights.filter(f => f.badge >= 0);
  if (gyms.map(f => f.badge).join() !== '0,1,2,3,4,5,6,7') warn(`Orden-Bits der Arenen: ${gyms.map(f => f.badge).join()} (erwartet 0–7 der Reihe nach)`);
  const capFights = fights.filter(f => f.cap >= 0).map(f => f.cap);
  if (capFights.join() !== levelCaps.map((c, i) => i).join()) warn(`Cap-Kämpfe ${capFights.join()} ≠ Level-Caps 0–${levelCaps.length - 1}`);
}
// Orden-Bilder je Bit (PokeAPI sprites/badges, an den Bildern bestimmt: 33 Trio … 42 Wellen; 40 = Eisorden aus S/W)
const badgeImages = [34, 35, 36, 37, 38, 39, 41, 42]
  .map(n => `https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/badges/${n}.png`);

// ── Schreiben (ein Eintrag pro Zeile, damit Änderungen in Git lesbar bleiben) ─
const data = {
  format: 1,
  game: 'b2w2',              // gilt für beide Editionen; welche geladen ist, sagt „variants“ (Spielschlüssel in core/games.cpp)
  gameName: 'Schwarz 2 / Weiß 2',
  variants: { black2: 'Schwarz 2', white2: 'Weiß 2' },
  generation: 5,
  sprites: 'https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/pokemon/versions/generation-v/black-white/',
  // Entwicklung an einem Ort (Magnezone, Folipurba, Glaziola): Ort in S2/W2 – Elektrolithhöhle, Ewigenwald, Wendelberg
  evoPlaces: { level_magnetic_field: 'Lv.-Up in der Elektrolithhöhle', level_moss_rock: 'Lv.-Up am Moosfelsen (Ewigenwald)',
    level_ice_rock: 'Lv.-Up am Eisfelsen (Wendelberg)' },
  generatedBy: 'tools/pokehub/gen-data-b2w2.mjs',
  // Bilder für die Run-Seite: Trainer = trainerSprites + fights[].sprite + „.png“, Orden je Bit
  trainerSprites: 'https://play.pokemonshowdown.com/sprites/trainers/',
  badgeImages,
  types, typeChart, eggGroups, growthRates, expTables, natures, machines, items, abilities, moves, locations,
  metLocations, maps, routes, placeAnchors, levelCaps, fights, species,
};
const listKeys = new Set(['types', 'typeChart', 'eggGroups', 'growthRates', 'expTables', 'natures', 'machines', 'items', 'abilities', 'moves', 'locations', 'maps', 'routes', 'placeAnchors', 'levelCaps', 'fights', 'species']);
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
console.log(`  ${species.length - 1} Pokémon (${species.filter(s => s && s.forms).length} mit Formen), ${moves.length - 1} Attacken, ${abilities.length - 1} Fähigkeiten, ${machines.length} TM/VM, ${types.length} Typen, ${items.length} Items`);
console.log(`  ${locations.length} Orte mit wilden Pokémon (${tablesUsed.size} Tabellen), ${wildCount} Fundort-Einträge, ${species.filter(s => s && s.wild).length} Pokémon wild anzutreffen`);
console.log(`  ${maps.length} Zonen (${maps.filter(m => m.loc).length} mit Ortsname, ${maps.filter(m => m.wild).length} mit wilden Pokémon), ${routes.length} Orte für Erstbegegnungen, ${placeAnchors.length} Orte ohne`);
console.log(`  ${femaleSprites.size} mit Weibchen-Sprite, ${levelCaps.length} Level-Caps, ${fights.length} Story-Kämpfe, Platin-Gegenprobe ${ptSame}/493 gleich`);
if (caps.length) console.log(`  Level-Caps aus dem Spiel statt Hub: ${caps.join(', ')}`);
if (warnings.length) {
  console.log(`\n${warnings.length} Hinweise:`);
  for (const w of warnings) console.log('  - ' + w);
}
