#!/usr/bin/env node
/*
 * PokéHub Emu – prüft den Schadensrechner aus nuzlocke-core gegen den Hub (DamageCalc/app.js calculate() + mechanics.js).
 * calculate() wird aus app.js ausgeschnitten und mit nachgebildeten Eingabefeldern ($), state, pokeForGen … ausgeführt –
 * also wirklich der Hub-Code, nicht nachgebaut. Verglichen werden alle 16 Würfe (normal, Volltreffer, Folgetreffer),
 * KP, KO-Chance (DMG.koChance/sureHits) und Initiative.
 *
 * Aufruf (aus dem Repo-Ordner, nach dem Bauen):
 *   node tools/pokehub/check-damage.mjs --hub /c/Users/Cziec/Dateien/PokemonHub-PWA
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
const data = JSON.parse(fs.readFileSync('src/nuzlocke/data/pt-original.json', 'utf8'));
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

// Nachgebildete Seite: Eingabefelder, Zustand, PokeAPI-Helfer, Ausgabe abfangen
const mocks = `
var state = { gen: 4, atk: null, def: null, move: null, cond: { burn: false, sun: false, rain: false, screens: false } };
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
vm.runInContext(mocks + hubCode + `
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
let seed = 4242;
const rnd = () => (seed = (seed * 1103515245 + 12345) % 2147483648) / 2147483648;
const pick = (list) => list[Math.floor(rnd() * list.length)];
const int = (a, b) => a + Math.floor(rnd() * (b - a + 1));
const FX = ['huge-power', 'pure-power', 'hustle', 'guts', 'adaptability', 'technician', 'solar-power', 'tinted-lens', 'overgrow',
  'blaze', 'torrent', 'swarm', 'levitate', 'flash-fire', 'volt-absorb', 'water-absorb', 'motor-drive', 'dry-skin', 'thick-fat',
  'heatproof', 'filter', 'solid-rock', 'wonder-guard', 'swift-swim', 'chlorophyll'];
const ITEMS = ['choice-band', 'choice-specs', 'choice-scarf', 'life-orb', 'expert-belt', 'muscle-band', 'wise-glasses', 'type-boost',
  'light-ball', 'thick-club', 'resist-berry', 'metal-powder'];
const damaging = data.moves.filter(m => m && m.cat !== 'status');
const special = ['dragon-rage', 'sonic-boom', 'seismic-toss', 'night-shade', 'explosion', 'self-destruct', 'brick-break']
  .map(k => data.moves.find(m => m && m.key === k));
const typeKeys = data.types.map(t => t.key);

function makeSide() {
  const id = int(1, 493);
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
for (let i = 0; i < 6000; i++) {
  const mv = rnd() < 0.08 ? pick(special) : rnd() < 0.03 ? pick(data.moves.filter(m => m && m.cat === 'status')) : pick(damaging);
  cases.push({
    atk: makeSide(), def: makeSide(), move: mv.id,
    power: mv.varPower ? (rnd() < 0.8 ? int(10, 150) : 0) : (rnd() < 0.05 ? int(10, 150) : 0),
    burn: rnd() < 0.15, screens: rnd() < 0.2, weather: pick(['none', 'none', 'sun', 'rain']), pinch: rnd() < 0.3,
    hp: rnd() < 0.6 ? 100 : int(1, 100),
  });
}
const casesFile = path.join(os.tmpdir(), 'pokehub-damage-cases.json');
fs.writeFileSync(casesFile, JSON.stringify(cases.map(({ atk, def, ...c }) => ({
  ...c, atk: { ...atk, data: undefined }, def: { ...def, data: undefined } }))));

const out = execFileSync('bash', ['scripts/msys.sh',
  `./build/nuzlocke_check.exe src/nuzlocke/data/pt-original.json damage '${casesFile.replace(/\\/g, '/')}'`],
  { encoding: 'utf8', maxBuffer: 256 * 1024 * 1024 });
const core = JSON.parse(out);

// ── Vergleichen ──
const CLASS = { phys: 'physical', spec: 'special', status: 'status' };
let wrong = 0, results = 0, messages = 0;
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
const close = (a, b) => Math.abs(a - b) < 1e-9;
cases.forEach((c, i) => {
  const mv = data.moves[c.move];
  const h = ctx.run({ ...c, moveKey: mv.key, moveType: typeKeys[mv.type], movePower: mv.power, moveClass: CLASS[mv.cat], priority: mv.prio });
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
  const r = h.r;
  if (!k.ok) return fail(`Hub: Ergebnis, Kern: Meldung „${k.message}“`);
  if (!same(r.rolls, k.rolls)) return fail(`Würfe Hub ${r.rolls} ≠ Kern ${k.rolls}`);
  if (!same(r.crits, k.crits)) return fail(`Volltreffer Hub ${r.crits} ≠ Kern ${k.crits}`);
  if (!same(r.later || r.rolls, k.later)) return fail(`Folgetreffer Hub ≠ Kern`);
  if (!same(r.laterCrits || r.crits, k.laterCrits)) return fail(`Folge-Volltreffer Hub ≠ Kern`);
  if (r.hp !== k.hp || (r.hpCur ?? r.hp) !== k.hpCur) return fail(`KP Hub ${r.hp}/${r.hpCur} ≠ Kern ${k.hp}/${k.hpCur}`);
  if (r.speed.atk !== k.speedAtk || r.speed.def !== k.speedDef) return fail(`Initiative Hub ${r.speed.atk}/${r.speed.def} ≠ Kern ${k.speedAtk}/${k.speedDef}`);
  const cur = r.hpCur ?? r.hp;
  for (const [later, first, kk, name] of [[r.later || r.rolls, r.rolls, k.ko, 'KO'], [r.laterCrits || r.crits, r.crits, k.koCrit, 'KO Volltreffer']]) {
    const ko = DMG.koChance(later, cur, 8, first);
    const hits = ko ? ko.hits : 0, chance = ko ? ko.chance : 0;
    if (hits !== kk.hits || !close(chance, kk.chance)) return fail(`${name} Hub ${hits}/${chance} ≠ Kern ${kk.hits}/${kk.chance}`);
    if (ko && ko.chance < 1) {
      const sure = DMG.sureHits(later, cur, first);
      if ((sure || 0) !== kk.sure) return fail(`${name} sicher ab Hub ${sure} ≠ Kern ${kk.sure}`);
    }
  }
});
console.log(`${cases.length} Fälle: ${results} Ergebnisse, ${messages} Meldungen – ${wrong} abweichend`);
process.exit(wrong ? 1 : 0);
