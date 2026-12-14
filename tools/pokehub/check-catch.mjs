#!/usr/bin/env node
/*
 * PokéHub Emu – prüft die Fangchance aus nuzlocke-core gegen den Hub (Catchrate/main.js, Gen 3–4-Formel probGen34).
 * Der Hub-Code wird nicht nachgebaut, sondern direkt aus main.js ausgeschnitten und ausgeführt (Hilfsfunktionen,
 * Ball-Liste, estimateHp, probGen34). Fälle: alle 493 Pokémon in einer Standardlage plus zufällige Lagen.
 *
 * Aufruf (aus dem Repo-Ordner, nach dem Bauen):
 *   node tools/pokehub/check-catch.mjs --hub /c/Users/Cziec/Dateien/PokemonHub-PWA
 *   node tools/pokehub/check-catch.mjs --gen5      (S2/W2, siehe unten – braucht den Hub nicht)
 *
 * Gen 5: Der Hub rechnet Gen 5 nur vereinfacht (P = a ÷ 255, ohne Wackler und Kritischen Fang). Geprüft wird deshalb
 * gegen eine eigene, wörtliche Übertragung von pokebw2 CheckBallCapture/GetBallCaptureMod/GetDarkGrassCaptureMod/
 * CheckCriticalCapture (src/battle/server/server_flow_sub.c) mit BigInt-Festkomma wie NitroSDK fx_cp.c – unabhängig
 * vom C++-Code geschrieben. Zusätzlich wird der Ablauf des Spiels mit echten Zufallszahlen simuliert (Monte Carlo),
 * damit auch die Formel „Kritisch → 1 Wackler, sonst 3“ für die Wahrscheinlichkeit stimmt.
 */
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import vm from 'node:vm';

if (process.argv.includes('--gen5')) {
  await import('./check-catch5.mjs');
  process.exit(process.exitCode || 0);
}
const hubArg = process.argv.indexOf('--hub');
if (hubArg < 0) { console.error('Fehlt: --hub <PokemonHub-PWA>'); process.exit(2); }
const HUB = path.resolve(process.argv[hubArg + 1]);
const data = JSON.parse(fs.readFileSync('src/nuzlocke/data/pt-original.json', 'utf8'));

// ── Hub-Code ausschneiden und laden ──
const src = fs.readFileSync(path.join(HUB, 'Catchrate', 'main.js'), 'utf8');
const cut = (from, to) => {
  const a = src.indexOf(from), b = src.indexOf(to, a);
  if (a < 0 || b < 0) throw new Error(`Hub-Code nicht gefunden: ${from}`);
  return src.slice(a, b);
};
const code = [
  cut('function nestMult', '// ── Game definitions'),
  cut('const BALLS = [', 'const BALLS_EN'),
  cut('function estimateHp', '// ── Gen 5+'),
  'var selectedPokemon = null; this.BALLS = BALLS; this.probGen34 = probGen34; this.setMon = m => { selectedPokemon = m; };',
].join('\n');
const hub = {};
vm.createContext(hub);
vm.runInContext(code, hub);
const ballById = Object.fromEntries(hub.BALLS.map(b => [b.id, b]));

// ── Fälle ──
let seed = 12345;
const rnd = () => (seed = (seed * 1103515245 + 12345) % 2147483648) / 2147483648;
const pick = (list) => list[Math.floor(rnd() * list.length)];
const cases = [];
for (let id = 1; id <= 493; id++) cases.push({ species: id, level: 20, hp: 50, status: 'none', turn: 1 });
for (let i = 0; i < 4000; i++) {
  cases.push({
    species: 1 + Math.floor(rnd() * 493),
    level: 1 + Math.floor(rnd() * 100),
    hp: pick([100, 75, 50, 33, 25, 10, 5, 1]) + (rnd() < 0.3 ? Math.round(rnd() * 9) : 0),
    falseSwipe: rnd() < 0.1,
    status: pick(['none', 'none', 'sleep', 'other']),
    firstTurn: rnd() < 0.3, dark: rnd() < 0.3, diving: rnd() < 0.3, caught: rnd() < 0.3,
    turn: 1 + Math.floor(rnd() * 35),
  });
}
const casesFile = path.join(os.tmpdir(), 'pokehub-catch-cases.json');
fs.writeFileSync(casesFile, JSON.stringify(cases));

// ── Kern rechnen lassen ──
const out = execFileSync('bash', ['scripts/msys.sh',
  `./build/nuzlocke_check.exe src/nuzlocke/data/pt-original.json catch '${casesFile.replace(/\\/g, '/')}'`],
  { encoding: 'utf8', maxBuffer: 64 * 1024 * 1024 });
const core = JSON.parse(out);

// ── Vergleichen ──
const HUB_ID = { 'poke-ball': 'poke', 'great-ball': 'great', 'ultra-ball': 'ultra', 'master-ball': 'master', 'safari-ball': 'safari',
  'net-ball': 'net', 'dive-ball': 'dive', 'nest-ball': 'nest', 'repeat-ball': 'repeat', 'timer-ball': 'timer',
  'luxury-ball': 'luxury', 'premier-ball': 'premier', 'dusk-ball': 'dusk', 'heal-ball': 'heal', 'quick-ball': 'quick' };
let checked = 0, wrong = 0;
cases.forEach((c, i) => {
  const s = data.species[c.species];
  hub.setMon({ id: c.species, captureRate: s.catchRate, baseHp: s.stats[0], types: s.types.map(t => data.types[t].key),
    weightKg: s.weightHg / 10, baseSpeed: s.stats[5] });
  const conds = { formulaGen: 4, gen: 4, hpPercent: c.hp, status: c.status === 'other' ? 'paralysis' : c.status,
    firstTurn: !!c.firstTurn, dark: !!c.dark, diving: !!c.diving, caughtBefore: !!c.caught, fishing: false,
    enemyLevel: c.level, playerLevel: 50, turns: c.turn, types: s.types.map(t => data.types[t].key),
    weightKg: s.weightHg / 10, baseSpeed: s.stats[5], falseSwipe: !!c.falseSwipe };
  for (const [key, p] of Object.entries(core[i])) {
    const ball = ballById[HUB_ID[key]];
    const expected = ball.id === 'master' ? 1 : hub.probGen34(ball, conds);
    checked++;
    if (Math.abs(expected - p) > 1e-12) {
      wrong++;
      if (wrong <= 15) console.log(`  ✗ ${s.de} Lv${c.level} ${c.hp}% ${c.status} ${key}: Hub ${expected}, core ${p}`);
    }
  }
});
console.log(`${checked} Ball-Chancen in ${cases.length} Lagen geprüft, ${wrong} abweichend`);
process.exit(wrong ? 1 : 0);
