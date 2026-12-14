#!/usr/bin/env node
/*
 * PokéHub Emu – prüft den Schadensrechner aus nuzlocke-core gegen den Hub (DamageCalc/app.js calculate() + mechanics.js).
 * calculate() wird aus app.js ausgeschnitten und mit nachgebildeten Eingabefeldern ($), state, pokeForGen … ausgeführt –
 * also wirklich der Hub-Code, nicht nachgebaut. Verglichen werden alle 16 Würfe (normal, Volltreffer, Folgetreffer),
 * KP, KO-Chance (DMG.koChance/sureHits) und Initiative.
 *
 * Aufruf (aus dem Repo-Ordner, nach dem Bauen):
 *   node tools/pokehub/check-damage.mjs --hub /c/Users/Cziec/Dateien/PokemonHub-PWA          (Platin, Gen 4)
 *   node tools/pokehub/check-damage.mjs --hub /c/Users/Cziec/Dateien/PokemonHub-PWA --gen5   (S2/W2, Gen 5)
 *
 * Gen 5 – wo der Kern bewusst vom Hub abweicht (nach dem Decomp pokebw2), wird der Hub-Code hier passend ergänzt bzw.
 * der Fall umgeformt, damit trotzdem der echte Hub-Code rechnet:
 *   - Muskelband/Schlauglas: 4505/4096 statt 1,1 (ItemAttackValueToRatio) → Hub-Zeile ersetzt
 *   - Juwel (nicht im Hub): ×1,5 auf die Stärke nach den anderen Stärke-Faktoren → Hub-Zeile ergänzt; erster Treffer =
 *     Hub mit Juwel, Folgetreffer = Hub ohne Item
 *   - Evolith nur bei Pokémon, die sich entwickeln können → sonst rechnet der Hub ohne Item
 *   - Psychoschock/Psychostoß/Mystoschwert: Hub rechnet mit Verteidigungs-Werten im Spezial-Verteidigungs-Platz
 *   - Schmarotzer: Hub rechnet mit Angriffs-Werten des Ziels im Angriffs-Platz (gleiches Level)
 */
import { execFileSync } from 'node:child_process';
import { createRequire } from 'node:module';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import vm from 'node:vm';

const require = createRequire(import.meta.url);
const hubArg = process.argv.indexOf('--hub');
if (hubArg < 0) { console.error('Fehlt: --hub <PokemonHub-PWA>'); process.exit(2); }
const HUB = path.resolve(process.argv[hubArg + 1]);
const GEN5 = process.argv.includes('--gen5');
const GEN = GEN5 ? 5 : 4;
const DATA_FILE = GEN5 ? 'src/nuzlocke/data/b2w2-original.json' : 'src/nuzlocke/data/pt-original.json';
const data = JSON.parse(fs.readFileSync(DATA_FILE, 'utf8'));
const SPECIES = data.species.length - 1;
const DMG = require(path.join(HUB, 'DamageCalc', 'mechanics.js'));

// ── Hub-Code ausschneiden ──
const src = fs.readFileSync(path.join(HUB, 'DamageCalc', 'app.js'), 'utf8');
const cut = (from, to) => {
  const a = src.indexOf(from), b = src.indexOf(to, a + from.length);
  if (a < 0 || b < 0) throw new Error(`Hub-Code nicht gefunden: ${from}`);
  return src.slice(a, b);
};
const line = (start) => {
  const a = src.indexOf(start);
  if (a < 0) throw new Error(`Hub-Zeile nicht gefunden: ${start}`);
  return src.slice(a, src.indexOf('\n', a));
};
const hubCode = [
  cut('const NATURES = {', '// Offizielle deutsche Namen'),
  cut('const EXPLOSION_MOVES', '// ── PokeAPI'),
  cut('function readNum(', '// ── Fähigkeiten und Items'),
  cut('const ABILITY_FX = {', '// Fähigkeiten in der Generation'),
  line('const abilityActive = '),
  line('const abilityOf = '),
  line('const itemOf = '),
  line('const stageOf = '),
  cut('function currentHp(', '// Das gerade bearbeitete Feld'),
  line('const breaksScreens = '),
  cut('function calculate() {', '// ── Ergebnis'),
].join('\n');
// Gen 5: Hub-Zeilen wie im Spiel (siehe oben)
let hubPatched = hubCode;
if (GEN5) {
  const patch = (from, to) => {
    if (!hubPatched.includes(from)) throw new Error(`Hub-Zeile für Gen 5 nicht gefunden: ${from}`);
    hubPatched = hubPatched.replace(from, to);
  };
  patch("if (aIt === 'muscle-band' && physical) bpMods.push(1.1);",
    "if (aIt === 'muscle-band' && physical) bpMods.push(g >= 5 ? 4505 / 4096 : 1.1);");
  patch("if (aIt === 'wise-glasses' && !physical) bpMods.push(1.1);",
    "if (aIt === 'wise-glasses' && !physical) bpMods.push(g >= 5 ? 4505 / 4096 : 1.1);\n  if (aIt === 'gem') bpMods.push(1.5);");
  patch("const ITEMS = {", "const ITEMS = {\n  'gem': { gen: 5, side: 'atk' },");
}

// Nachgebildete Seite: Eingabefelder, Zustand, PokeAPI-Helfer, Ausgabe abfangen
const mocks = `
var state = { gen: ${GEN}, atk: null, def: null, move: null, cond: { burn: false, sun: false, rain: false, screens: false } };
var hpNow = null, inputs = {}, captured = null;
function $(id) { return inputs[id] || { value: '', checked: false }; }
function pokeForGen(p) { return { types: p.types, base: p.base }; }
function moveForGen(m) { return { type: m.type, power: m.power, damageClass: m.damageClass }; }
function t(k) { return k; }
function isEn() { return false; }
function abilityName(n) { return n; }
function moveName(m) { return m.name; }
function renderResults(r) { captured = { kind: 'result', r }; }
function renderMessage(m) { captured = { kind: 'msg', m }; }
function renderMissing() { captured = { kind: 'missing' }; }
`;
const ctx = { DMG };
vm.createContext(ctx);
vm.runInContext(mocks + hubPatched + `
this.run = function (c) {
  const NAT = Object.keys(NATURES);
  const mon = (s) => {
    const sp = s.data;
    return { name: sp.key, types: sp.types, base: { hp: sp.stats[0], attack: sp.stats[1], defense: sp.stats[2],
      sp_attack: sp.stats[3], sp_defense: sp.stats[4], speed: sp.stats[5] } };
  };
  state.atk = mon(c.atk); state.def = mon(c.def);
  state.move = { name: c.moveKey, type: c.moveType, power: c.movePower, damageClass: c.moveClass, introGen: 1, priority: c.priority };
  state.cond = { burn: !!c.burn, sun: c.weather === 'sun', rain: c.weather === 'rain', screens: !!c.screens };
  hpNow = c.hp >= 100 ? null : { pct: c.hp };
  inputs = {};
  const set = (id, v) => { inputs[id] = { value: String(v), checked: !!v }; };
  for (const role of ['atk', 'def']) {
    const s = c[role];
    set(role + '-level', s.level);
    inputs[role + '-nature'] = { value: NAT[s.nature] };
    const ids = { hp: 0, atk: 1, def: 2, spa: 3, spd: 4, spe: 5 };
    for (const [k, i] of Object.entries(ids)) { set(role + '-' + k + '-iv', s.iv[i]); set(role + '-' + k + '-ev', s.ev[i]); }
    for (const [k, v] of Object.entries(s.stages)) set(role + '-' + k + '-stage', v);
    inputs[role + '-ability'] = { value: s.ability || '' };
    inputs[role + '-item'] = { value: s.item || '' };
    inputs[role + '-par'] = { value: '', checked: !!s.par };
  }
  inputs['move-power-override'] = { value: c.power ? String(c.power) : '' };
  inputs['atk-pinch'] = { value: '', checked: !!c.pinch };
  captured = null;
  calculate();
  return captured;
};`, ctx);

// ── Fälle ──
let seed = GEN5 ? 5151 : 4242;
const rnd = () => (seed = (seed * 1103515245 + 12345) % 2147483648) / 2147483648;
const pick = (list) => list[Math.floor(rnd() * list.length)];
const int = (a, b) => a + Math.floor(rnd() * (b - a + 1));
const FX = ['huge-power', 'pure-power', 'hustle', 'guts', 'adaptability', 'technician', 'solar-power', 'tinted-lens', 'overgrow',
  'blaze', 'torrent', 'swarm', 'levitate', 'flash-fire', 'volt-absorb', 'water-absorb', 'motor-drive', 'dry-skin', 'thick-fat',
  'heatproof', 'filter', 'solid-rock', 'wonder-guard', 'swift-swim', 'chlorophyll',
  ...(GEN5 ? ['lightning-rod', 'storm-drain', 'sap-sipper', 'multiscale'] : [])];
const ITEMS = ['choice-band', 'choice-specs', 'choice-scarf', 'life-orb', 'expert-belt', 'muscle-band', 'wise-glasses', 'type-boost',
  'light-ball', 'thick-club', 'resist-berry', 'metal-powder', ...(GEN5 ? ['gem', 'eviolite', 'gem', 'eviolite'] : [])];
const damaging = data.moves.filter(m => m && m.cat !== 'status');
const special = ['dragon-rage', 'sonic-boom', 'seismic-toss', 'night-shade', 'explosion', 'self-destruct', 'brick-break',
  ...(GEN5 ? ['psyshock', 'psystrike', 'secret-sword', 'foul-play', 'psyshock', 'foul-play'] : [])]
  .map(k => data.moves.find(m => m && m.key === k));
if (special.some(m => !m)) throw new Error('Besondere Attacke fehlt in den Daten');
const typeKeys = data.types.map(t => t.key);
const DEFENSE_HITTERS = new Set(['psyshock', 'psystrike', 'secret-sword']);

function makeSide() {
  const id = int(1, SPECIES);
  const s = data.species[id];
  const form = s.forms && rnd() < 0.3 ? int(0, s.forms.length - 1) : -1;
  // Formen ohne eigene Werte („look“) übernehmen die Grundform, nur der Typ kann abweichen – wie beim Laden in C++
  const f = form >= 0 ? s.forms[form] : null;
  const b = !f ? s : f.look ? { ...s, types: f.types || s.types } : f;
  const abilityKeys = b.abilities.map(a => data.abilities[a].key);
  return {
    species: id, form, level: int(1, 100), nature: int(0, 24),
    iv: Array.from({ length: 6 }, () => rnd() < 0.5 ? 31 : int(0, 31)),
    ev: Array.from({ length: 6 }, () => rnd() < 0.5 ? 0 : int(0, 252)),
    stages: { atk: int(-6, 6), spa: int(-6, 6), def: int(-6, 6), spd: int(-6, 6), spe: int(-6, 6) },
    ability: rnd() < 0.5 ? pick(FX) : rnd() < 0.5 ? pick(abilityKeys) : '',
    item: rnd() < 0.5 ? pick(ITEMS) : '',
    par: rnd() < 0.15,
    data: { key: s.en, types: b.types.map(t => typeKeys[t]), stats: b.stats },
  };
}
const cases = [];
for (let i = 0; i < (GEN5 ? 12000 : 6000); i++) {
  const mv = rnd() < 0.08 ? pick(special) : rnd() < 0.03 ? pick(data.moves.filter(m => m && m.cat === 'status')) : pick(damaging);
  const c = {
    atk: makeSide(), def: makeSide(), move: mv.id,
    power: mv.varPower ? (rnd() < 0.8 ? int(10, 150) : 0) : (rnd() < 0.05 ? int(10, 150) : 0),
    burn: rnd() < 0.15, screens: rnd() < 0.2, weather: pick(['none', 'none', 'sun', 'rain']), pinch: rnd() < 0.3,
    hp: rnd() < 0.6 ? 100 : int(1, 100),
  };
  // Umformungen brauchen: Psychoschock ohne Metallstaub (Hub kennt ihn dort nicht), Schmarotzer mit gleichem Level
  if (GEN5 && DEFENSE_HITTERS.has(mv.key) && c.def.item === 'metal-powder') c.def.item = '';
  if (GEN5 && mv.key === 'foul-play') c.def.level = c.atk.level;
  cases.push(c);
}
const casesFile = path.join(os.tmpdir(), 'pokehub-damage-cases.json');
fs.writeFileSync(casesFile, JSON.stringify(cases.map(({ atk, def, ...c }) => ({
  ...c, atk: { ...atk, data: undefined }, def: { ...def, data: undefined } }))));

const out = execFileSync('bash', ['scripts/msys.sh',
  `./build/nuzlocke_check.exe ${DATA_FILE} damage '${casesFile.replace(/\\/g, '/')}'`],
  { encoding: 'utf8', maxBuffer: 256 * 1024 * 1024 });
const core = JSON.parse(out);

// ── Gen-5-Umformungen für den Hub ──
const NAT_STATS = ['attack', 'defense', 'speed', 'sp_attack', 'sp_defense'];
const natSign = (n, stat) => {
  const up = NAT_STATS[Math.floor(n / 5)], down = NAT_STATS[n % 5];
  return up === down ? 0 : up === stat ? 1 : down === stat ? -1 : 0;
};
const canEvolve = id => (data.species[id].evolutions || []).length > 0;
// Rechnung für die Schadenswerte (Initiative/KP kommen aus dem normalen Lauf)
function hubRollCase(c, mv) {
  const x = structuredClone(c);
  if (x.def.item === 'eviolite' && !canEvolve(x.def.species)) x.def.item = '';
  if (DEFENSE_HITTERS.has(mv.key)) {
    // Verteidigung in den Spezial-Verteidigungs-Platz: Basiswert, IV/EV, Stufe, Wesen (Ruhig + / Frech − / Robust)
    const sign = natSign(c.def.nature, 'defense');
    x.def.data.stats = [...x.def.data.stats];
    x.def.data.stats[4] = x.def.data.stats[2];
    x.def.iv[4] = x.def.iv[2]; x.def.ev[4] = x.def.ev[2];
    x.def.stages.spd = x.def.stages.def;
    x.def.nature = sign > 0 ? 20 : sign < 0 ? 4 : 0;
  }
  if (mv.key === 'foul-play') {
    // Angriff des Ziels in den Angriffs-Platz (gleiches Level): Basiswert, IV/EV, Stufe, Wesen (Solo + / Kühn − / Robust)
    const sign = natSign(c.def.nature, 'attack');
    x.atk.data.stats = [...x.atk.data.stats];
    x.atk.data.stats[1] = c.def.data.stats[1];
    x.atk.iv[1] = c.def.iv[1]; x.atk.ev[1] = c.def.ev[1];
    x.atk.stages.atk = c.def.stages.atk;
    x.atk.nature = sign > 0 ? 1 : sign < 0 ? 5 : 0;
  }
  return x;
}

// ── Vergleichen ──
const CLASS = { phys: 'physical', spec: 'special', status: 'status' };
let wrong = 0, results = 0, messages = 0;
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
const close = (a, b) => Math.abs(a - b) < 1e-9;
cases.forEach((c, i) => {
  const mv = data.moves[c.move];
  const moveInfo = { moveKey: mv.key, moveType: typeKeys[mv.type], movePower: mv.power, moveClass: CLASS[mv.cat], priority: mv.prio };
  const h = ctx.run({ ...c, ...moveInfo });
  const k = core[i];
  const fail = (what) => {
    wrong++;
    if (wrong <= 12) console.log(`  ✗ Fall ${i} (${data.species[c.atk.species].de} → ${data.species[c.def.species].de}, ${mv.de}): ${what}`);
  };
  if (!h || h.kind !== 'result') {
    messages++;
    if (k.ok) fail(`Hub: Meldung „${h && (h.m || h.kind)}“, Kern: Ergebnis`);
    return;
  }
  results++;
  if (!k.ok) return fail(`Hub: Ergebnis, Kern: Meldung „${k.message}“`);
  // Schadenswerte: erster Treffer (mit Juwel) und Folgetreffer (Juwel verbraucht)
  let first = h.r, after = h.r;
  if (GEN5) {
    const rc = hubRollCase(c, mv);
    first = ctx.run({ ...rc, ...moveInfo }).r;
    after = rc.atk.item === 'gem' ? ctx.run({ ...rc, atk: { ...rc.atk, item: '' }, ...moveInfo }).r : first;
  }
  const r = { rolls: first.rolls, crits: first.crits, later: after.later || after.rolls, laterCrits: after.laterCrits || after.crits };
  if (!same(r.rolls, k.rolls)) return fail(`Würfe Hub ${r.rolls} ≠ Kern ${k.rolls}`);
  if (!same(r.crits, k.crits)) return fail(`Volltreffer Hub ${r.crits} ≠ Kern ${k.crits}`);
  if (!same(r.later, k.later)) return fail(`Folgetreffer Hub ${r.later} ≠ Kern ${k.later}`);
  if (!same(r.laterCrits, k.laterCrits)) return fail(`Folge-Volltreffer Hub ≠ Kern`);
  const hr = h.r;
  if (hr.hp !== k.hp || (hr.hpCur ?? hr.hp) !== k.hpCur) return fail(`KP Hub ${hr.hp}/${hr.hpCur} ≠ Kern ${k.hp}/${k.hpCur}`);
  if (hr.speed.atk !== k.speedAtk || hr.speed.def !== k.speedDef) return fail(`Initiative Hub ${hr.speed.atk}/${hr.speed.def} ≠ Kern ${k.speedAtk}/${k.speedDef}`);
  const cur = hr.hpCur ?? hr.hp;
  for (const [later, firstHit, kk, name] of [[r.later, r.rolls, k.ko, 'KO'], [r.laterCrits, r.crits, k.koCrit, 'KO Volltreffer']]) {
    const ko = DMG.koChance(later, cur, 8, firstHit);
    const hits = ko ? ko.hits : 0, chance = ko ? ko.chance : 0;
    if (hits !== kk.hits || !close(chance, kk.chance)) return fail(`${name} Hub ${hits}/${chance} ≠ Kern ${kk.hits}/${kk.chance}`);
    if (ko && ko.chance < 1) {
      const sure = DMG.sureHits(later, cur, firstHit);
      if ((sure || 0) !== kk.sure) return fail(`${name} sicher ab Hub ${sure} ≠ Kern ${kk.sure}`);
    }
  }
});
console.log(`Gen ${GEN}: ${cases.length} Fälle: ${results} Ergebnisse, ${messages} Meldungen – ${wrong} abweichend`);
process.exit(wrong ? 1 : 0);
