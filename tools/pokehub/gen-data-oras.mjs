#!/usr/bin/env node
/*
 * PokéHub – erzeugt die eingebauten Originaldaten von Omega Rubin / Alpha Saphir (src/nuzlocke/data/oras-original.json).
 * Gegenstück zu gen-data-pt.mjs / gen-data-b2w2.mjs. Wird nur von Hand ausgeführt; das Ergebnis liegt im Repo.
 *
 * ORAS Phase 3: nur, was Kern und Run brauchen – Namen (Pokémon, Attacken, Items, Fähigkeiten, Wesen, Typen),
 * Fangorte, Basiswerte/Typen/Fähigkeiten/Wachstum (Anzeige, Box-Level) samt Formen, Entwicklungen (Familien). Noch
 * NICHT: Learnsets, TM-Liste, Beschreibungen, wilde Pokémon, Zonen, Level-Caps, Story-Kämpfe (spätere Phasen).
 *
 * Quellen (nichts davon von Hand abgetippt; es gibt keinen ORAS-Decomp):
 *  - PKHeX (kwsch/PKHeX, aus den Spielen gezogen): personal_ao (Basiswerte, Typen, Fähigkeiten, Fangrate, Geschlecht,
 *    Wachstum, Eigruppen, Items, Größe), evos_g6.pkl (Entwicklungen Gen 6). PKHeX-Texte nur zur Gegenprobe: sie haben
 *    die Namen der NEUESTEN Spiele (z. B. „Klaps“), ORAS sagt noch „Pfund“.
 *  - Pokémon Hub SaveViewer/data-oras.js (ORAS_DATA.text, vom Hub aus einer ORAS-ROM gezogen): alle Namen DE/EN wie im
 *    Spiel – Pokémon, Attacken, Fähigkeiten, Wesen, Items, Typen, Fangorte (alle vier Bereiche).
 *  - PokeAPI-CSV: Schlüssel von Attacken/Fähigkeiten/Items/Typen, Attacken-Werte (Typ, Klasse, Stärke, Genauigkeit,
 *    AP, Priorität) – Änderungen nach ORAS über move_changelog zurückgedreht; Formen (Schlüssel, nur im Kampf/Mega).
 *  - Hub data-oras.js: Formnamen DE/EN und Form-Bilder (formNames, formSprites) in Spiel-Reihenfolge.
 *  - Pokémon Hub: DamageCalc/mechanics.js (Typentabelle Gen 6).
 *  - pt-original.json: Eigruppen- und Wachstumsnamen, EP-Tabellen (in allen Generationen gleich).
 *  Gegenprobe: b2w2-original.json (Namen und Werte der Arten 1–649 bis auf Gen-6-Änderungen gleich).
 *
 * Aufruf (Node 18+, aus dem Repo-Ordner):
 *   node tools/pokehub/gen-data-oras.mjs --pkhex <pkhex-Klon> --pokeapi <csv-ordner> --hub <PokemonHub-PWA> --rom <OR.cxi>
 * Der PKHeX-Klon darf ohne Checkout sein (Dateien kommen per „git show HEAD:…“). Vorbereitung: tools/pokehub/README.md.
 * --rom liefert die Zonentabelle (GARC a/0/1/3, Eintrag 536 = zonedata, 536 × 0x38 Byte, ParentMap @0x1C & 0x1FF)
 * samt wild-Flag (Einträge 0–535, LZ11) für maps[].
 */
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { createRequire } from 'node:module';
import vm from 'node:vm';

const require = createRequire(import.meta.url);

// ── Argumente ────────────────────────────────────────────────────────────────
const args = Object.fromEntries(process.argv.slice(2).reduce((acc, a, i, all) => {
  if (a.startsWith('--')) acc.push([a.slice(2), all[i + 1]]);
  return acc;
}, []));
for (const k of ['pkhex', 'pokeapi', 'hub']) {
  if (!args[k]) { console.error(`Fehlt: --${k} <pfad>`); process.exit(1); }
}
const PKHEX = path.resolve(args.pkhex);
const CSV_DIR = path.resolve(args.pokeapi);
const HUB = path.resolve(args.hub);
const ROM = args.rom ? path.resolve(args.rom) : '';
const OUT = path.resolve(args.out || 'src/nuzlocke/data/oras-original.json');
const PT_FILE = path.resolve(args.pt || 'src/nuzlocke/data/pt-original.json');
const B2W2_FILE = path.resolve(args.b2w2 || 'src/nuzlocke/data/b2w2-original.json');

const warnings = [];
const warn = (msg) => warnings.push(msg);

const SPECIES_COUNT = 721;   // Volcanion
const MOVE_COUNT = 621;      // Hyperraumwirbel (Hoopa) – letzte Attacke in ORAS
const ABILITY_COUNT = 191;   // Deltawind
const ITEM_COUNT = 775;      // höchste Item-Nummer in ORAS (wie Hub oras-save.js maxItem)
const VERSION_GROUP = 16;    // PokeAPI omega-ruby-alpha-sapphire

// ── Hilfen ───────────────────────────────────────────────────────────────────
const readJson = (file) => JSON.parse(fs.readFileSync(file, 'utf8'));
const pkhexFile = (p) => execFileSync('git', ['-C', PKHEX, 'show', `HEAD:PKHeX.Core/Resources/${p}`], { maxBuffer: 64 << 20 });
// Textdatei: eine Zeile je Nummer (Zeile 1 = Nummer 0), leere Zeilen zählen mit
const pkhexText = (p) => pkhexFile(p).toString('utf8').replace(/^﻿/, '').split(/\r?\n/);
const pkhexNames = (name, lang) => pkhexText(`text/other/${lang}/text_${name}_${lang}.txt`);
// Namen wie im Spiel: Hub data-oras.js (window.ORAS_DATA, aus der ORAS-ROM)
const HUB_ORAS = (() => {
  const ctx = { window: {} };
  vm.runInNewContext(fs.readFileSync(path.join(HUB, 'SaveViewer', 'data-oras.js'), 'utf8'), ctx);
  return ctx.window.ORAS_DATA;
})();
const text = (name, lang) => {
  const t = HUB_ORAS.text[lang][name];
  if (!t) throw new Error(`Hub data-oras.js: text.${lang}.${name} fehlt`);
  return t;
};
// Gegenprobe gegen PKHeX: wie viele Namen anders (erwartet: umbenannte Attacken o. ä.)
const nameCheck = {};
const comparePkhex = (label, ours, theirs, from, to) => {
  let n = 0;
  for (let i = from; i <= to; i++) if ((ours[i] || '') !== (theirs[i] || '')) n++;
  nameCheck[label] = n;
};

function parseCsv(file) {
  const t = fs.readFileSync(path.join(CSV_DIR, file), 'utf8');
  const rows = [];
  let row = [], field = '', quoted = false;
  for (let i = 0; i < t.length; i++) {
    const c = t[i];
    if (quoted) {
      if (c === '"' && t[i + 1] === '"') { field += '"'; i++; }
      else if (c === '"') quoted = false;
      else field += c;
    } else if (c === '"') quoted = true;
    else if (c === ',') { row.push(field); field = ''; }
    else if (c === '\n' || c === '\r') {
      if (c === '\r' && t[i + 1] === '\n') i++;
      row.push(field); field = '';
      if (row.length > 1 || row[0] !== '') rows.push(row);
      row = [];
    } else field += c;
  }
  if (field || row.length) { row.push(field); rows.push(row); }
  const head = rows.shift();
  return rows.map(r => Object.fromEntries(head.map((h, i) => [h, r[i]])));
}
const trimZeros = (a) => { while (a.length && !a[a.length - 1]) a.pop(); return a; };
const num = (s) => (s === undefined || s === '' ? null : Number(s));

// ── Tabellen, die in allen Generationen gleich sind ─────────────────────────
const PT = readJson(PT_FILE);
const { eggGroups, growthRates, expTables } = PT;

// ── Typen ────────────────────────────────────────────────────────────────────
// Spiel-Nummern 0 Normal … 16 Unlicht, 17 Fee (PokeAPI-Nummer − 1)
const typeDe = text('types', 'de'), typeEn = text('types', 'en');
const typeKeys = parseCsv('types.csv').filter(t => Number(t.id) >= 1 && Number(t.id) <= 18)
  .sort((a, b) => a.id - b.id).map(t => t.identifier);
const types = typeKeys.map((key, i) => ({ key, de: typeDe[i], en: typeEn[i] }));
if (types[17].key !== 'fairy' || types[17].de !== 'Fee') warn(`Typ 17 ist ${types[17].key}/${types[17].de}, erwartet fairy/Fee`);
const DMG = require(path.join(HUB, 'DamageCalc', 'mechanics.js'));
const chart6 = DMG.chartFor(6);
const typeChart = typeKeys.map(atk => typeKeys.map(def => {
  const v = (chart6[atk] || {})[def];
  return v === undefined ? 1 : v;
}));

// ── Namen ────────────────────────────────────────────────────────────────────
const natureDe = text('natures', 'de'), natureEn = text('natures', 'en');
const natures = natureDe.slice(0, 25).map((de, i) => ({ de, en: natureEn[i] }));

const itemDe = text('items', 'de'), itemEn = text('items', 'en');
comparePkhex('Items', itemDe, pkhexText('text/items/text_Items_de.txt'), 1, ITEM_COUNT);
const itemKey = {};
const itemIdent = Object.fromEntries(parseCsv('items.csv').map(r => [r.id, r.identifier]));
for (const r of parseCsv('item_game_indices.csv'))
  if (r.generation_id === '6') itemKey[Number(r.game_index)] = itemIdent[r.item_id];
const items = [];
for (let i = 0; i <= ITEM_COUNT; i++) {
  // unbenutzte Nummern heißen „???“ → leer
  const de = itemDe[i] === '???' ? '' : (itemDe[i] || ''), en = itemEn[i] === '???' ? '' : (itemEn[i] || '');
  items.push(itemKey[i] ? { key: itemKey[i], de, en } : { de, en });
}

const abilityDe = text('abilities', 'de'), abilityEn = text('abilities', 'en');
comparePkhex('Fähigkeiten', abilityDe, pkhexNames('Abilities', 'de'), 1, ABILITY_COUNT);
const abilityKey = Object.fromEntries(parseCsv('abilities.csv').map(r => [Number(r.id), r.identifier]));
const abilities = [null];
for (let i = 1; i <= ABILITY_COUNT; i++)
  abilities.push({ id: i, key: abilityKey[i] || '', de: abilityDe[i], en: abilityEn[i] });

// ── Attacken (PokeAPI-Werte, Änderungen nach ORAS zurückgedreht) ────────────
const moveDe = text('moves', 'de'), moveEn = text('moves', 'en');
comparePkhex('Attacken', moveDe, pkhexNames('Moves', 'de'), 1, MOVE_COUNT);
const moveRows = Object.fromEntries(parseCsv('moves.csv').map(r => [Number(r.id), r]));
// move_changelog: Werte VOR der genannten Version-Group → für ORAS gilt die früheste Änderung danach
const changes = {};
for (const r of parseCsv('move_changelog.csv')) {
  const vg = Number(r.changed_in_version_group_id);
  if (vg <= VERSION_GROUP) continue;
  (changes[r.move_id] = changes[r.move_id] || []).push({ ...r, vg });
}
const CAT = { 1: 'status', 2: 'phys', 3: 'spec' };
let rolledBack = 0;
const moves = [null];
for (let i = 1; i <= MOVE_COUNT; i++) {
  const r = moveRows[i];
  if (!r) { warn(`Attacke ${i} fehlt in PokeAPI`); moves.push({ id: i, de: moveDe[i], en: moveEn[i] }); continue; }
  const v = { type: num(r.type_id), power: num(r.power), pp: num(r.pp), accuracy: num(r.accuracy), priority: num(r.priority),
    effect_chance: num(r.effect_chance) };
  const ch = (changes[r.id] || []).sort((a, b) => a.vg - b.vg);
  for (const f of ['type', 'power', 'pp', 'accuracy', 'priority', 'effect_chance']) {
    const col = f === 'type' ? 'type_id' : f;
    const c = ch.find(x => x[col] !== '');
    if (c) { v[f] = num(c[col]); rolledBack++; }
  }
  const cat = CAT[r.damage_class_id] || 'status';
  moves.push({
    id: i, key: r.identifier, de: moveDe[i], en: moveEn[i], type: (v.type || 1) - 1, cat,
    power: v.power || 0, ...(cat !== 'status' && v.power === null ? { varPower: true } : {}),
    acc: v.accuracy || 0, pp: v.pp || 0, prio: v.priority || 0, chance: v.effect_chance || 0,
  });
}

// ── Fangorte (Hub: aus der ROM; Gegenprobe PKHeX text_xy_*, gilt für X/Y und ORAS) ───────────────
const metBank = (n) => {
  const de = text(n === '00000' ? 'loc0' : `loc${n}`, 'de'), en = text(n === '00000' ? 'loc0' : `loc${n}`, 'en');
  comparePkhex(`Fangorte ${n}`, de, pkhexText(`text/locations/gen6/text_xy_${n}_de.txt`), 1, de.length - 1);
  return de.map((d, i) => ({ de: d || '', en: en[i] || '' }));
};
const metLocations = { '0': metBank('00000'), '30000': metBank('30000'), '40000': metBank('40000'), '60000': metBank('60000') };
for (const [b, n, probe] of [['0', 354, [170, 'Wurzelheim']], ['30000', 2, [1, 'Linktausch']], ['40000', 3, [2, 'Entfernter Ort']],
  ['60000', 3, [2, 'Pensionsleiter']]]) {
  if (metLocations[b].length < n) warn(`Fangorte ${b}: ${metLocations[b].length} Namen, erwartet ≥ ${n}`);
  if (metLocations[b][probe[0]].de !== probe[1]) warn(`Fangorte ${b}: Nr. ${probe[0]} = „${metLocations[b][probe[0]].de}“, erwartet „${probe[1]}“`);
}

// ── Pokémon (personal_ao) ────────────────────────────────────────────────────
const PERSONAL_SIZE = 0x50;   // PKHeX PersonalInfo6AO.SIZE
const personal = pkhexFile('byte/personal/personal_ao');
if (personal.length % PERSONAL_SIZE) warn(`personal_ao: Größe ${personal.length} kein Vielfaches von 0x50`);
const pEntry = (i) => {
  const o = i * PERSONAL_SIZE, b = personal;
  const u16 = (x) => b[o + x] | (b[o + x + 1] << 8);
  const ev = u16(0x0A);
  return {
    // Spiel: KP, Ang, Vert, Init, SpAng, SpVert → GameData: KP, Ang, Vert, SpAng, SpVert, Init
    stats: [b[o], b[o + 1], b[o + 2], b[o + 4], b[o + 5], b[o + 3]],
    types: [b[o + 6], b[o + 7]], catchRate: b[o + 8],
    evYield: [(ev >> 0) & 3, (ev >> 2) & 3, (ev >> 4) & 3, (ev >> 8) & 3, (ev >> 10) & 3, (ev >> 6) & 3],
    items: [u16(0x0C), u16(0x0E), u16(0x10)], gender: b[o + 0x12], hatchCycles: b[o + 0x13], friendship: b[o + 0x14],
    growth: b[o + 0x15], eggGroups: [b[o + 0x16], b[o + 0x17]], abilities: [b[o + 0x18], b[o + 0x19], b[o + 0x1A]],
    formStats: u16(0x1C), formCount: b[o + 0x20], baseExp: u16(0x22), height: u16(0x24), weight: u16(0x26),
  };
};

// Entwicklungen: evos_g6.pkl (BinLinker „g6“: u16 Anzahl, dann je Eintrag u16 Anfang/Ende), Einträge à 8 Byte:
// u8 Art, u8 –, u16 Wert, u16 Ziel, u8 Form (255 = bleibt), u8 Level (PKHeX EvolutionSet.GetMethod). Index = Eintrag
// in personal_ao (Grundformen = Nummer der Art)
const evoFile = pkhexFile('byte/evolve/evos_g6.pkl');
const evoCount = evoFile[2] | (evoFile[3] << 8);
const evoEntries = (i) => {
  if (i >= evoCount) return [];
  const at = 4 + i * 2, start = evoFile[at] | (evoFile[at + 1] << 8), end = evoFile[at + 2] | (evoFile[at + 3] << 8);
  const out = [];
  for (let o = start; o + 8 <= end; o += 8)
    out.push({ type: evoFile[o], arg: evoFile[o + 2] | (evoFile[o + 3] << 8), species: evoFile[o + 4] | (evoFile[o + 5] << 8),
      form: evoFile[o + 6], level: evoFile[o + 7] });
  return out;
};
// PKHeX EvolutionType → Schlüssel wie in den anderen Daten (gen-data-b2w2.mjs EVO); neu in Gen 6 ab 28
const EVO_TYPE = {
  1: 'level_happiness', 2: 'level_happiness_day', 3: 'level_happiness_night', 4: 'level', 5: 'trade',
  6: 'trade_with_held_item', 7: 'trade_with_species', 8: 'use_item', 9: 'level_atk_gt_def', 10: 'level_atk_eq_def',
  11: 'level_atk_lt_def', 12: 'level_pid_low', 13: 'level_pid_high', 14: 'level_ninjask', 15: 'level_shedinja',
  16: 'level_beauty', 17: 'use_item_male', 18: 'use_item_female', 19: 'level_with_held_item_day',
  20: 'level_with_held_item_night', 21: 'level_know_move', 22: 'level_species_in_party', 23: 'level_male',
  24: 'level_female', 25: 'level_magnetic_field', 26: 'level_moss_rock', 27: 'level_ice_rock',
  28: 'level_upside_down', 29: 'level_affection_move_type', 30: 'level_dark_type_in_party', 31: 'level_rain',
  32: 'level_day', 33: 'level_night', 34: 'level_female_form',
};
const ITEM_ARG = new Set(['use_item', 'use_item_male', 'use_item_female', 'trade_with_held_item', 'level_with_held_item_day',
  'level_with_held_item_night']);
function evolution(e, from) {
  const method = EVO_TYPE[e.type];
  if (!method) { warn(`Nr. ${from}: Entwicklungsart ${e.type} unbekannt`); return null; }
  const out = { to: e.species, method };
  if (e.level) out.level = e.level;
  if (ITEM_ARG.has(method)) out.item = e.arg;
  else if (method === 'level_know_move') out.move = e.arg;
  else if (method === 'level_species_in_party') out.species = e.arg;
  else if (method === 'level_affection_move_type') out.moveType = e.arg;
  else if (method === 'level_beauty') { out.beauty = e.arg; delete out.level; }
  // Level-Arten tragen das Level zusätzlich im Wert
  else if (e.arg && e.arg !== e.level) warn(`Nr. ${from} → ${e.species}: Wert ${e.arg} bei ${method} nicht verstanden`);
  if (e.form !== 255) out.form = e.form;   // 255 = Form bleibt
  return out;
}

// Formen: Werte aus personal_ao (eigener Eintrag ab FormStatsIndex, sonst „look“ = Werte der Grundform), Namen und
// Bilder aus dem Hub, Schlüssel und „nur im Kampf“ aus PokeAPI (Formen bis ORAS, je Art nach „order“ sortiert)
const pokemonSpecies = Object.fromEntries(parseCsv('pokemon.csv').map(r => [r.id, Number(r.species_id)]));
const apiFormsOf = {};
for (const r of parseCsv('pokemon_forms.csv')) {
  // Grundformen stehen bei PokeAPI mit einer späten Version-Group drin – die gibt es immer
  const base = Number(r.pokemon_id) < 10000 && r.is_default === '1';
  if (!base && Number(r.introduced_in_version_group_id) > VERSION_GROUP) continue;
  const sp = pokemonSpecies[r.pokemon_id];
  if (sp && sp <= SPECIES_COUNT) (apiFormsOf[sp] = apiFormsOf[sp] || []).push(r);
}
// Spiel-Reihenfolge: form_order (Kyurem Weiß vor Schwarz, Mega X vor Y). Weicht bei Pikachu ab (Cosplay steht im
// Spiel hinten) → hat der Hub eine eindeutige Liste derselben Formen (formsOf), gilt die.
for (const l of Object.values(apiFormsOf)) l.sort((a, b) => a.form_order - b.form_order || a.pokemon_id - b.pokemon_id);
let formCount = 0;
const hubOrder = [];   // Arten, deren Formen-Reihenfolge aus dem Hub kommt
function battleFields(p) {
  const [a1, a2, ah] = p.abilities;
  return {
    types: [...new Set(p.types)], stats: p.stats,
    abilities: [...new Set([a1, a2].filter(Boolean))], ...(ah && ah !== a1 && ah !== a2 ? { hidden: ah } : {}),
    catchRate: p.catchRate, baseExp: p.baseExp, evYield: p.evYield, gender: p.gender, growth: p.growth,
    eggGroups: [...new Set(p.eggGroups)].filter(g => g > 0 && g < eggGroups.length),
    hatchCycles: p.hatchCycles, friendship: p.friendship, heldItems: trimZeros(p.items.slice()),
    heightDm: p.height, weightHg: p.weight, learnset: { level: [] },
  };
}
function formsOf(id, p) {
  if (p.formCount <= 1) return null;
  const names = HUB_ORAS.formNames[id] || { de: [], en: [] };
  let api = apiFormsOf[id] || [];
  if (api.length !== p.formCount) warn(`Nr. ${id}: ${p.formCount} Formen im Spiel, PokeAPI ${api.length} – ohne Schlüssel`);
  const hubApi = HUB_ORAS.apiForms[id];
  if (hubApi && api.length === p.formCount && hubApi.join() !== api.map(r => r.identifier).join()) {
    const byName = Object.fromEntries(api.map(r => [r.identifier, r]));
    if (new Set(hubApi).size === hubApi.length && hubApi.every(k => byName[k])) {
      api = hubApi.map(k => byName[k]);
      hubOrder.push(`${id}`);
    } else warn(`Nr. ${id}: Hub-Formenliste ${hubApi} nicht eindeutig – PokeAPI-Reihenfolge ${api.map(r => r.form_identifier)}`);
  }
  const out = [];
  for (let f = 1; f < p.formCount; f++) {
    const r = api.length === p.formCount ? api[f] : null;
    const own = p.formStats ? pEntry(p.formStats + f - 1) : null;
    const sprite = HUB_ORAS.formSprites[`${id}-${f}`];
    out.push({
      game: f, key: r ? r.form_identifier : '', de: names.de[f] || '', en: names.en[f] || '',
      ...(sprite ? { sprite } : {}),
      ...(r && (r.is_battle_only === '1' || r.is_mega === '1') ? { battleOnly: true } : {}),
      ...(own ? battleFields(own) : { look: true }),
    });
    formCount++;
  }
  return out;
}

const speciesDe = text('species', 'de'), speciesEn = text('species', 'en');
comparePkhex('Pokémon', speciesDe, pkhexNames('Species', 'de'), 1, SPECIES_COUNT);
const species = [null];
for (let id = 1; id <= SPECIES_COUNT; id++) {
  const p = pEntry(id);
  const evolutions = evoEntries(id).map(e => evolution(e, id)).filter(Boolean)
    .filter(e => { if (e.to > SPECIES_COUNT) { warn(`Nr. ${id}: Ziel ${e.to} gibt es in ORAS nicht`); return false; } return true; });
  const forms = formsOf(id, p);
  const formDe = forms ? (HUB_ORAS.formNames[id] || { de: [] }).de[0] || '' : '';
  const formEn = forms ? (HUB_ORAS.formNames[id] || { en: [] }).en[0] || '' : '';
  species.push({
    id, de: speciesDe[id], en: speciesEn[id], ...(formDe ? { formDe } : {}), ...(formEn ? { formEn } : {}),
    // gleiche Fähigkeit doppelt nur einmal (wie gen-data-b2w2.mjs); versteckte nur, wenn es eine eigene ist
    ...battleFields(p),
    evolutions,
    ...(forms ? { forms } : {}),
  });
}

// ── Gegenproben ──────────────────────────────────────────────────────────────
// S2/W2-Daten (Arten 1–649): Namen gleich; Werte/Typen nur dort anders, wo Gen 6 sie geändert hat (Fee-Typ, Werte)
const B2W2 = readJson(B2W2_FILE);
let nameDiff = 0, statDiff = 0, typeDiff = 0, evoDiff = 0;
for (let id = 1; id <= 649; id++) {
  const a = species[id], b = B2W2.species[id];
  if (a.de !== b.de || a.en !== b.en) { nameDiff++; warn(`Nr. ${id}: Name ${a.de}/${a.en} ≠ S2/W2 ${b.de}/${b.en}`); }
  if (a.stats.join() !== b.stats.join()) statDiff++;
  if (a.types.join() !== b.types.join()) typeDiff++;
  if (a.evolutions.map(e => e.to).sort().join() !== b.evolutions.map(e => e.to).sort().join()) {
    evoDiff++;
    warn(`Nr. ${id} ${a.de}: Entwicklungsziele ${a.evolutions.map(e => e.to)} ≠ S2/W2 ${b.evolutions.map(e => e.to)}`);
  }
}
for (let i = 1; i <= 559; i++)
  if (moves[i].de !== B2W2.moves[i].de) warn(`Attacke ${i}: ${moves[i].de} ≠ S2/W2 ${B2W2.moves[i].de}`);
// Basiswerte: Hub data-oras.js personal kommt aus irgendeiner ROM (evtl. gewürfelt) – nur Hinweis, Quelle bleibt PKHeX
let hubStats = 0;
for (let id = 1; id <= SPECIES_COUNT; id++) {
  const h = HUB_ORAS.personal[id];
  if (h && [h[0], h[1], h[2], h[4], h[5], h[3]].join() !== species[id].stats.join()) hubStats++;
}
const growthMax = Math.max(...species.slice(1).map(s => s.growth));
if (growthMax >= expTables.length) warn(`Wachstum ${growthMax} ohne EP-Tabelle`);

// ── Zonen (maps[], Phase 5 Teil 1): aus GARC a/0/1/3 einer ORAS-.cxi (wie Hub Bosse/oras-rom.js) ──
// Eintrag 536 = zonedata (536 × 0x38 Byte, ParentMap = u16@0x1C & 0x1FF = Fangort-Nr. in metLocations['0']),
// Einträge 0–535 (LZ11) = wilde Pokémon je Zone (für wild: true/false).
const maps = [];
if (ROM) {
  const OrasRom = require(path.join(HUB, 'Bosse', 'oras-rom.js'));
  const rom = await OrasRom.openPath(ROM);
  const garc = OrasRom._internal.garc(await rom.file(OrasRom.FILES.wild));
  const zd = garc[garc.length - 2];
  if (!zd || zd.length % 0x38 !== 0) throw new Error(`zonedata in ${OrasRom.FILES.wild} unerwartet (${zd?.length})`);
  const count = zd.length / 0x38;
  const dv = new DataView(zd.buffer, zd.byteOffset, zd.byteLength);
  const wt = OrasRom._internal.wildTable(garc.map(b => (b.length && b[0] === 0x11 ? OrasRom._internal.lz11(b) : b)));
  for (let z = 0; z < count; z++) {
    const loc = dv.getUint16(z * 0x38 + 0x1C, true) & 0x1FF;
    if (loc && !metLocations['0'][loc]?.de) warn(`Zone ${z}: Fangort ${loc} ohne Namen`);
    maps.push({ key: `zone_${z}`, loc, type: 'none', wild: !!wt[z] });
  }
  // Gegenprobe gegen Nicos ORAS-Dumps (CLAUDE.md 8.6): Zone 27 Route 104 (210), 29 Route 106 (214), 78 Granithöhle (280)
  if (maps[27]?.loc !== 210 || maps[29]?.loc !== 214 || maps[78]?.loc !== 280)
    warn(`Zonen-Gegenprobe passt nicht: 27=${maps[27]?.loc}, 29=${maps[29]?.loc}, 78=${maps[78]?.loc}`);
} else {
  warn('--rom nicht angegeben: maps[] bleibt leer (Zone → Ortsname fehlt)');
}

// ── Orte für die Erstbegegnung (Phase 6, Regeln CLAUDE.md 10.1): routes (mit wilden Pokémon) + placeAnchors (Städte/Orte ohne) ──
// Reihenfolge entlang der Hoenn-Story (nur für Anzeige „davor · hier · danach“ auf der Begegnungen-Seite).
// Nur Fangort-Nummern aus maps[] (Hoenn 170–354), damit „Siegesstraße“ (298) / „Pokémon Liga“ (202) nicht mit Kalos (104/106) kollidieren.
const ROUTE_ORDER = [
  // Start → Arena 1 (Metarost City)
  'Wurzelheim', 'Route 101', 'Rosaltstadt', 'Route 103', 'Route 102', 'Blütenburg City', 'Route 104', 'Blütenburgwald',
  'Metarost City', 'Route 116', 'Metaflurtunnel',
  // Arena 2 (Faustauhaven) → Graphitport City
  'Route 105', 'Route 106', 'Faustauhaven', 'Granithöhle', 'Route 107', 'Route 108', 'Seewoge Malvenfroh', 'Route 109',
  'Graphitport City',
  // Arena 3 (Malvenfroh City) → Arena 4 (Bad Lavastadt)
  'Route 110', 'Malvenfroh City', 'Neu Malvenfroh', 'Route 117', 'Wiesenflur', 'Route 111', 'Wüstenruine', 'Route 112',
  'Feuriger Pfad', 'Route 113', 'Laubwechselfeld', 'Route 114', 'Meteorfälle', 'Route 115', 'Schlotberg', 'Steilpass',
  'Bad Lavastadt',
  // Arena 5 (Blütenburg) → Insel im Süden → Arena 6 (Baumhausen City)
  'Route 118', 'Insel im Süden', 'Route 119', 'Baumhausen City', 'Route 120', 'Sonnengrotte', 'Grabmal',
  // Seegrasulb City → Pyroberg → Arena 7 (Moosbach City)
  'Route 121', 'Safari-Zone', 'Route 122', 'Pyroberg', 'Route 123', 'Seegrasulb City', 'Team Magmas Versteck',
  'Team Aquas Versteck', 'Route 124', 'Moosbach City', 'Route 125', 'Küstenhöhle',
  // Tiefseehöhle → Urzeithöhle → Arena 8 (Xeneroville) → Ozean → Liga
  'Route 127', 'Route 128', 'Tiefseehöhle', 'Route 126', 'Xeneroville', 'Urzeithöhle', 'Luftraum',
  'Route 129', 'Route 130', 'Route 131', 'Floßbrunn', 'Route 132', 'Route 133', 'Route 134', 'Siegelkammer', 'Inselhöhle',
  'Prachtpolis City', 'Siegesstraße', 'Pokémon Liga',
  // Delta-Episode, Wunder-Orte (Gleitflug) & Nachspiel
  'Himmelturm', 'Wunderwald', 'Wunderhöhle', 'Wundereiland', 'Wunderberg', 'Kampfresort',
  'MS Tide', 'Wilder Wald', 'Namenlose Ebene', 'Unerforschte Höhle', 'Rätselhafte Höhle', 'Höhle der Spaltung',
  'Sichelinsel', 'Geheiminsel', 'Geheime Küste', 'Geheime Blumenwiese', 'Geheimbasis',
];
const routes = [], placeAnchors = [];
if (maps.length) {
  const wildLocs = new Set(maps.filter(m => m.wild && m.loc).map(m => m.loc));
  const mapLocs = new Set(maps.map(m => m.loc).filter(Boolean));
  const locsOf = {};   // Name → Hoenn-Fangort-Nummern (nur aus maps[])
  for (const l of mapLocs) {
    const de = metLocations['0'][l]?.de;
    if (de) (locsOf[de] = locsOf[de] || []).push(l);
  }
  for (const ids of Object.values(locsOf)) ids.sort((a, b) => a - b);
  for (const name of ROUTE_ORDER) {
    const locs = locsOf[name];
    if (!locs) { warn(`Ortsliste: ${name} gibt es in Hoenn nicht`); continue; }
    if (locs.some(l => wildLocs.has(l))) routes.push({ name, locs });
    else placeAnchors.push({ name, locs, after: routes.length - 1 });
  }
  for (const l of wildLocs)
    if (!routes.some(r => r.locs.includes(l))) warn(`Ortsliste: Fangort ${l} (${metLocations['0'][l]?.de}) hat wilde Pokémon, fehlt aber`);
  if (new Set(ROUTE_ORDER).size !== ROUTE_ORDER.length) warn('Ortsliste: ein Name steht doppelt');
}

// ── Level-Caps & Story-Kämpfe (Run-Seite, ORAS Phase 9) ──────────────────────────────────────────────────────────
// Quellen: Hub Duo/level-caps.js („omega-rubin-alpha-saphir“: Typen & Caps) und Hub Bosse/bosses-oras.json (aus einer
// ORAS-ROM: Trainer-IDs, deutsche/englische Namen & Klassen, Orte, Ass-Level).
// Story-Reihenfolge der Hoenn-Hauptstory: Rivale, Heiko, Team-Vorstände/-Bosse (editionsabhängig v: omegaruby /
// alphasapphire), 8 Arenen, Top Vier, Champ Troy. Hinweis zu bosses-oras.json: RIVAL_3 (674–679) ist das Partner-Team
// des Rivalen in den Meteorfällen (kein Gegner) und BOSS_MAXIE_2/ARCHIE_2 (Tiefseehöhle) kommt erst NACH Arena 7
// (VM Taucher) – hier in echter Spielreihenfolge.
const capCtx = {
  document: { addEventListener() {}, getElementById() { return null; } },
  window: {},
  localStorage: { getItem() { return null; }, setItem() {} },
};
vm.createContext(capCtx);
vm.runInContext(fs.readFileSync(path.join(HUB, 'Duo', 'level-caps.js'), 'utf8') + '\nthis.LEVEL_CAPS = LEVEL_CAPS;', capCtx);
const HUB_BOSSES = readJson(path.join(HUB, 'Bosse', 'bosses-oras.json'));
const bossByKey = Object.fromEntries(HUB_BOSSES.story.map(s => [s.key, s]));
const formatName = (s) => String(s || '').replace(/([A-Za-zÄÖÜäöüß])&([A-Za-zÄÖÜäöüß])/g, '$1 & $2');
const findHoennLoc = (deName) => {
  const hit = metLocations['0'].find((e, idx) => idx >= 170 && e && e.de === deName);
  if (!hit) warn(`Story-Ort „${deName}“ nicht in Hoenn-Fangorten gefunden`);
  return hit || { de: deName, en: deName };
};

const CAP_KEYS = [
  'LEADER_ROXANNE', 'LEADER_BRAWLY', 'LEADER_WATTSON', 'LEADER_FLANNERY',
  'LEADER_NORMAN', 'LEADER_WINONA', 'LEADER_TATE_LIZA', 'LEADER_WALLACE',
  'ELITE_FOUR_SIDNEY', 'ELITE_FOUR_PHOEBE', 'ELITE_FOUR_GLACIA', 'ELITE_FOUR_DRAKE',
  'CHAMPION_STEVEN',
];
const levelCaps = capCtx.LEVEL_CAPS['omega-rubin-alpha-saphir'].entries.map((e, i) => {
  const b = bossByKey[CAP_KEYS[i]];
  const t = b ? HUB_BOSSES.trainers[Object.values(b.ids)[0]] : null;
  const champion = /^Champion /.test(e.name);
  const deBase = t ? formatName(t.nd) : e.name;
  const de = champion ? 'Champ ' + deBase : deBase;
  return { cap: e.cap, de, en: e.name, type: e.type || '', final: !!e.isE4 };
});
if (levelCaps.length !== 13) warn(`${levelCaps.length} Level-Caps statt 13`);

const STORY = [
  { key: 'RIVAL_ROUTE_103', rival: true, sprite: 'may', spriteAlt: 'brendan' },
  { key: 'LEADER_ROXANNE', badge: 0, cap: 0, sprite: 'roxanne-gen6' },
  { key: 'LEADER_BRAWLY', badge: 1, cap: 1, sprite: 'brawly-gen6' },
  { key: 'RIVAL_ROUTE_110', rival: true, sprite: 'may', spriteAlt: 'brendan' },
  { key: 'WALLY_MAUVILLE', sprite: 'wally' },
  { key: 'LEADER_WATTSON', badge: 2, cap: 2, sprite: 'wattson' },
  { key: 'ADMIN_TABITHA_1', v: 'omegaruby', placeDe: 'Meteorfälle', partnerRival: true, sprite: 'tabitha' },
  { key: 'ADMIN_SHELLY_1', v: 'alphasapphire', placeDe: 'Meteorfälle', partnerRival: true, sprite: 'shelly' },
  { key: 'ADMIN_TABITHA_2', v: 'omegaruby', sprite: 'tabitha' },
  { key: 'ADMIN_SHELLY_2', v: 'alphasapphire', sprite: 'shelly' },
  { key: 'BOSS_MAXIE_1', v: 'omegaruby', sprite: 'maxie-gen6' },
  { key: 'BOSS_ARCHIE_1', v: 'alphasapphire', sprite: 'archie-gen6' },
  { key: 'LEADER_FLANNERY', badge: 3, cap: 3, sprite: 'flannery-gen6' },
  { key: 'LEADER_NORMAN', badge: 4, cap: 4, sprite: 'norman-gen6' },
  { key: 'ADMIN_COURTNEY_1', v: 'omegaruby', placeDe: 'Insel im Süden', partner: 'Troy', sprite: 'courtney' },
  { key: 'ADMIN_MATT_1', v: 'alphasapphire', placeDe: 'Insel im Süden', partner: 'Troy', sprite: 'matt' },
  { key: 'ADMIN_TABITHA_3', v: 'omegaruby', sprite: 'tabitha' },
  { key: 'ADMIN_SHELLY_3', v: 'alphasapphire', sprite: 'shelly' },
  { key: 'RIVAL_ROUTE_119', rival: true, sprite: 'may', spriteAlt: 'brendan' },
  { key: 'LEADER_WINONA', badge: 5, cap: 5, sprite: 'winona-gen6' },
  { key: 'ADMIN_COURTNEY_2', v: 'omegaruby', sprite: 'courtney' },
  { key: 'ADMIN_MATT_2', v: 'alphasapphire', sprite: 'matt' },
  { key: 'RIVAL_LILYCOVE', rival: true, sprite: 'may', spriteAlt: 'brendan' },
  { key: 'ADMIN_COURTNEY_3', v: 'omegaruby', sprite: 'courtney' },
  { key: 'ADMIN_MATT_3', v: 'alphasapphire', sprite: 'matt' },
  { key: 'LEADER_TATE_LIZA', badge: 6, cap: 6, sprite: 'tateandliza-gen6' },
  { key: 'BOSS_MAXIE_2', v: 'omegaruby', sprite: 'maxie-gen6' },
  { key: 'BOSS_ARCHIE_2', v: 'alphasapphire', sprite: 'archie-gen6' },
  { key: 'LEADER_WALLACE', badge: 7, cap: 7, sprite: 'wallace-gen6' },
  { key: 'WALLY_VICTORY_ROAD', sprite: 'wally' },
  { key: 'ELITE_FOUR_SIDNEY', cap: 8, sprite: 'sidney' },
  { key: 'ELITE_FOUR_PHOEBE', cap: 9, sprite: 'phoebe-gen6' },
  { key: 'ELITE_FOUR_GLACIA', cap: 10, sprite: 'glacia' },
  { key: 'ELITE_FOUR_DRAKE', cap: 11, sprite: 'drake-gen3' },
  { key: 'CHAMPION_STEVEN', cap: 12, sprite: 'steven-gen6' },
];

const capDiffs = [];
const fights = STORY.map(s => {
  const b = bossByKey[s.key];
  if (!b) throw new Error(`Story-Kampf ${s.key} fehlt in Hub Bosse/bosses-oras.json`);
  const ids = Object.values(b.ids);
  const t = HUB_BOSSES.trainers[ids[0]];
  const aces = ids.map(id => Math.max(...HUB_BOSSES.trainers[id].p.map(m => m[2])));
  if (new Set(aces).size > 1) warn(`Kampf ${s.key}: Höchstlevel je Variante verschieden (${aces.join('/')}) – nehme das höchste`);
  const ace = Math.max(...aces);
  const loc = s.placeDe ? findHoennLoc(s.placeDe)
    : t.l != null ? { de: HUB_BOSSES.locs[t.l].de, en: HUB_BOSSES.locs[t.l].en }
    : { de: '', en: '' };
  if (!loc.de) warn(`Kampf ${s.key}: ohne Ort`);
  const cap = s.cap ?? -1;
  const badge = s.badge ?? -1;
  if (cap >= 0 && levelCaps[cap].cap !== ace) {
    capDiffs.push(`${levelCaps[cap].de} ${levelCaps[cap].cap} → ${ace}`);
    levelCaps[cap].cap = ace;
  }
  const out = {
    key: s.key,
    cls: s.key,
    ...(s.v ? { v: s.v } : {}),
    kind: s.rival ? { de: 'Rivalin', en: 'Rival' } : { de: t.cd, en: t.ce },
    ...(s.rival ? { kindAlt: { de: 'Rivale', en: 'Rival' } } : {}),
    name: s.rival ? { de: 'Maike', en: 'May' } : { de: formatName(t.nd), en: formatName(t.ne) },
    place: loc,
    rival: !!s.rival,
    ids,
    ace,
    cap,
    badge,
    done: badge >= 0 ? { kind: 'badge', id: badge } : { kind: 'none' },
    sprite: s.sprite,
    ...(s.spriteAlt ? { spriteAlt: s.spriteAlt } : {}),
    ...(s.partnerRival ? { partnerRival: true } : {}),
    ...(s.partner ? { partner: s.partner } : {}),
  };
  return out;
});
{
  const gyms = fights.filter(f => f.badge >= 0);
  if (gyms.map(f => f.badge).join() !== '0,1,2,3,4,5,6,7') warn(`Orden-Bits der Arenen: ${gyms.map(f => f.badge).join()}`);
  const capFights = fights.filter(f => f.cap >= 0).map(f => f.cap);
  if (capFights.join() !== levelCaps.map((_, i) => i).join()) warn(`Cap-Kämpfe ${capFights.join()} ≠ 0–12`);
  const orCount = fights.filter(f => !f.v || f.v === 'omegaruby').length;
  const asCount = fights.filter(f => !f.v || f.v === 'alphasapphire').length;
  if (orCount !== asCount) warn(`Story-Kämpfe ungleich: OR ${orCount}, AS ${asCount}`);
}
// Orden-Bilder je Bit (0 Stein … 7 Schauer): 3D-Orden aus der ORAS-ROM im Hub (Bosse/tools/build-badges-oras.py)
const badgeImages = ['stone', 'knuckle', 'dynamo', 'heat', 'balance', 'feather', 'mind', 'rain']
  .map(b => `https://nicoczieczor.github.io/Pokemon-Hub/Bosse/sprites/badge-${b}.png`);

// ── Schreiben (ein Eintrag pro Zeile, damit Änderungen in Git lesbar bleiben) ─
const data = {
  format: 1,
  game: 'oras',              // gilt für beide Editionen (Spielschlüssel in core/games.cpp)
  gameName: 'Omega Rubin / Alpha Saphir',
  variants: { omegaruby: 'Omega Rubin', alphasapphire: 'Alpha Saphir' },
  generation: 6,
  // Große Bilder wie im Hub (SaveViewer/hub-save.js): 3D-Renderbilder aus Pokémon HOME (weich skaliert)
  sprites: 'https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/pokemon/other/home/',
  generatedBy: 'tools/pokehub/gen-data-oras.mjs',
  // Bilder für die Run-Seite: Trainer von Pokémon Showdown (80 × 80), Orden aus dem Hub (ORAS-ROM)
  trainerSprites: 'https://play.pokemonshowdown.com/sprites/trainers/',
  badgeImages,
  types, typeChart, eggGroups, growthRates, expTables, natures, machines: [], items, abilities, moves, metLocations, maps, placeAnchors, routes, levelCaps, fights, species,
};
const listKeys = new Set(['types', 'typeChart', 'eggGroups', 'growthRates', 'expTables', 'natures', 'machines', 'items', 'abilities', 'moves', 'maps', 'placeAnchors', 'routes', 'levelCaps', 'fights', 'species']);
const list = (v, indent) => (v.length ? `[\n${v.map(x => indent + JSON.stringify(x)).join(',\n')}\n${indent.slice(2)}]` : '[]');
const body = Object.entries(data).map(([k, v]) => {
  if (listKeys.has(k)) return `  ${JSON.stringify(k)}: ${list(v, '    ')}`;
  if (k === 'metLocations')
    return `  ${JSON.stringify(k)}: {\n${Object.entries(v).map(([b, l]) => `    ${JSON.stringify(b)}: ${list(l, '      ')}`).join(',\n')}\n  }`;
  return `  ${JSON.stringify(k)}: ${JSON.stringify(v)}`;
}).join(',\n');
fs.mkdirSync(path.dirname(OUT), { recursive: true });
fs.writeFileSync(OUT, `{\n${body}\n}\n`);

console.log(`Geschrieben: ${OUT} (${(fs.statSync(OUT).size / 1024).toFixed(0)} KB)`);
console.log(`  ${species.length - 1} Pokémon (${species.filter(s => s && s.forms).length} mit ${formCount} Formen), ${moves.length - 1} Attacken (${rolledBack} Werte auf ORAS zurückgedreht), ${abilities.length - 1} Fähigkeiten, ${items.length} Items, ${types.length} Typen`);
console.log(`  Fangorte: ${Object.entries(metLocations).map(([b, l]) => `${b}: ${l.filter(e => e.de).length}`).join(', ')}; Zonen: ${maps.length} (${maps.filter(m => m.wild).length} wild); Routen: ${routes.length}, Anker: ${placeAnchors.length}`);
console.log(`  Run-Seite: ${levelCaps.length} Level-Caps, ${fights.length} Story-Einträge (${fights.filter(f => !f.v || f.v === 'omegaruby').length} je Edition)`);
if (capDiffs.length) console.log(`  Level-Caps aus dem Spiel statt Hub: ${capDiffs.join(', ')}`);
console.log(`  Gegenprobe S2/W2 (1–649): ${nameDiff} Namen, ${statDiff} Basiswerte, ${typeDiff} Typen, ${evoDiff} Entwicklungsziele anders`);
console.log(`  Namen anders als PKHeX (neueste Spiele): ${Object.entries(nameCheck).map(([k, n]) => `${k} ${n}`).join(', ')}`);
console.log(`  Basiswerte anders als Hub data-oras.js: ${hubStats}; Formen-Reihenfolge aus dem Hub: Nr. ${hubOrder.join(', ') || '–'}`);
if (warnings.length) {
  console.log(`\n${warnings.length} Hinweise:`);
  for (const w of warnings) console.log('  - ' + w);
}
