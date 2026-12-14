#!/usr/bin/env node
/*
 * PokéHub Emu – prüft die Gen-5-Fangchance (S2/W2) aus nuzlocke-core gegen eine eigene Übertragung des Spielcodes.
 * Aufruf über check-catch.mjs --gen5 (oder direkt). Quelle: fuddlesworth/pokebw2 src/battle/server/server_flow_sub.c
 * (CheckBallCapture, GetDarkGrassCaptureMod, GetBallCaptureMod, CheckCriticalCapture) und lib/nitro/src/fx/fx_cp.c
 * (FX_Div, FX_Sqrt) bzw. lib/nitro/include/nitro/fx.h (FX_MUL, FX32_CONST). Bewusst wörtlich und mit BigInt, nicht aus
 * dem C++-Code abgeschrieben.
 *
 * Abgebildete Eingaben (wie die Seite sie hat): Runde → turnCount = Runde − 1 (Timerball), „Erste Runde“ → Flottball
 * (im Spiel turnCount == 0), „Surfen oder Angeln“ → Tauchball, „Nachts oder Höhle“ → Finsterball.
 */
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';

const data = JSON.parse(fs.readFileSync('src/nuzlocke/data/b2w2-original.json', 'utf8'));
const typeKeys = data.types.map(t => t.key);

// ── NitroSDK-Festkomma ──
const FX32_CONST = x => BigInt(Math.trunc(x * 4096 + 0.5));
const FX_MUL = (a, b) => (a * b + 0x800n) >> 12n;
const FX_Div = (numer, denom) => ((numer << 32n) / denom + 0x80000n) >> 20n;   // DIVCNT 1: 64/32, Ergebnis gerundet
function isqrt(v) {
  if (v < 2n) return v;
  let x = BigInt(Math.floor(Math.sqrt(Number(v))));
  while (x * x > v) x--;
  while ((x + 1n) * (x + 1n) <= v) x++;
  return x;
}
const FX_Sqrt = x => (x > 0n ? (isqrt(BigInt.asUintN(32, x) << 32n) + 0x200n) >> 10n : 0n);
const FX32_ONE = 4096n;

function darkGrassMod(count) {
  if (count > 600) return FX32_ONE;
  if (count > 450) return FX32_CONST(0.9);
  if (count > 300) return FX32_CONST(0.8);
  if (count > 150) return FX32_CONST(0.7);
  if (count > 30) return FX32_CONST(0.5);
  return FX32_CONST(0.3);
}

// GetBallCaptureMod (Ball-Schlüssel wie PokeAPI)
function ballMod(ball, c, types, level) {
  switch (ball) {
    case 'great-ball': return FX32_CONST(1.5);
    case 'ultra-ball': return FX32_CONST(2);
    case 'net-ball': if (types.includes('water') || types.includes('bug')) return FX32_CONST(3); break;
    case 'dive-ball': if (c.diving) return FX32_CONST(3.5); break;
    case 'nest-ball':
      if (level < 30) {
        let bonus = 41 - level;
        if (bonus > 40) bonus = 40;
        return FX32_CONST(bonus) / 10n;
      }
      break;
    case 'repeat-ball': if (c.caught) return FX32_CONST(3); break;
    case 'timer-ball': {
      let ratio = BigInt(c.turn - 1) * FX32_CONST(0.3) + FX32_ONE;
      if (ratio > FX32_CONST(4)) ratio = FX32_CONST(4);
      return ratio;
    }
    case 'dusk-ball': if (c.dark) return FX32_CONST(3.5); break;
    case 'quick-ball': if (c.firstTurn) return FX32_CONST(5); break;
  }
  return FX32_ONE;
}

// CheckBallCapture bis zum Zufall: { value, critThreshold (Zufall 0…255 < x), shakeThreshold (Zufall 0…65535 < x) }
function captureParams(catchRate, ballFx, maxHp, hp, status, darkGrass, count) {
  const maxHP = BigInt(maxHp) * 3n;
  const base = maxHP - BigInt(hp) * 2n;
  let rate = base * 4096n;                       // FX32_CONST(base)
  if (darkGrass) rate = FX_MUL(rate, darkGrassMod(count));
  rate *= BigInt(catchRate);
  rate = FX_MUL(rate, ballFx) / maxHP;
  if (status === 'sleep') rate = FX_MUL(rate, FX32_CONST(2.5));
  else if (status === 'other') rate = FX_MUL(rate, FX32_CONST(1.5));
  const value = rate;                            // PassPower_ApplyCapture: keine Pass-Kraft
  // CheckCriticalCapture
  let ratio = 0n;
  if (count > 600) ratio = FX32_CONST(2.5);
  else if (count > 450) ratio = FX32_CONST(2);
  else if (count > 300) ratio = FX32_CONST(1.5);
  else if (count > 150) ratio = FX32_CONST(1);
  else if (count > 30) ratio = FX32_CONST(0.5);
  let critThreshold = 0n;
  if (ratio) {
    let v = value > FX32_CONST(255) ? FX32_CONST(255) : value;
    v = FX_MUL(v, ratio) / 6n;
    critThreshold = v >> 12n;
  }
  const shakeThreshold = value >= FX32_CONST(255) ? null
    : FX_Div(FX32_CONST(65536), FX_Sqrt(FX_Sqrt(FX_Div(FX32_CONST(255), value)))) >> 12n;
  return { value, critThreshold: Number(critThreshold), shakeThreshold: shakeThreshold === null ? null : Number(shakeThreshold) };
}

function probability(q) {
  if (q.shakeThreshold === null) return 1;
  const pc = Math.min(256, Math.max(0, q.critThreshold)) / 256;
  const ps = Math.min(65536, Math.max(0, q.shakeThreshold)) / 65536;
  return pc * ps + (1 - pc) * ps ** 3;
}

// Der Ablauf im Spiel mit Zufallszahlen (BattleRandom(n) = 0 … n−1)
function simulate(q, rng) {
  const critical = rng(256) < q.critThreshold;
  if (q.shakeThreshold === null) return true;
  const shakes = critical ? 1 : 3;
  for (let i = 0; i < shakes; i++) if (!(rng(65536) < q.shakeThreshold)) return false;
  return true;
}

// ── Fälle ──
let seed = 2468;
const rnd = () => (seed = (seed * 1103515245 + 12345) % 2147483648) / 2147483648;
const pick = (list) => list[Math.floor(rnd() * list.length)];
const COUNTS = [0, 30, 31, 150, 151, 300, 301, 450, 451, 600, 601, 649];
const cases = [];
for (let id = 1; id <= 649; id++) cases.push({ species: id, level: 20, hp: 50, status: 'none', turn: 1, dexCaught: 0 });
for (let i = 0; i < 5000; i++) {
  cases.push({
    species: 1 + Math.floor(rnd() * 649),
    level: 1 + Math.floor(rnd() * 100),
    hp: pick([100, 75, 50, 33, 25, 10, 5, 1]) + (rnd() < 0.3 ? Math.round(rnd() * 9) : 0),
    falseSwipe: rnd() < 0.1,
    status: pick(['none', 'none', 'sleep', 'other']),
    firstTurn: rnd() < 0.3, dark: rnd() < 0.3, diving: rnd() < 0.3, caught: rnd() < 0.3,
    turn: 1 + Math.floor(rnd() * 20),
    darkGrass: rnd() < 0.3, dexCaught: pick(COUNTS),
  });
}
const casesFile = path.join(os.tmpdir(), 'pokehub-catch5-cases.json');
fs.writeFileSync(casesFile, JSON.stringify(cases));

const out = execFileSync('bash', ['scripts/msys.sh',
  `./build/nuzlocke_check.exe src/nuzlocke/data/b2w2-original.json catch '${casesFile.replace(/\\/g, '/')}'`],
  { encoding: 'utf8', maxBuffer: 64 * 1024 * 1024 });
const core = JSON.parse(out);

const BALLS = ['poke-ball', 'great-ball', 'ultra-ball', 'master-ball', 'net-ball', 'dive-ball', 'nest-ball', 'repeat-ball',
  'timer-ball', 'luxury-ball', 'premier-ball', 'dusk-ball', 'heal-ball', 'quick-ball'];
let checked = 0, wrong = 0;
const params = [];
cases.forEach((c, i) => {
  const s = data.species[c.species];
  const types = s.types.map(t => typeKeys[t]);
  const level = Math.max(1, c.level);
  const max = Math.floor((2 * s.stats[0] + 15) * level / 100) + level + 10;   // wie Hub estimateHp
  const cur = Math.min(max, c.falseSwipe ? 1 : Math.max(1, Math.round(max * c.hp / 100)));
  const keys = Object.keys(core[i]).sort();   // JSON-Objekt: Schlüssel alphabetisch
  if (keys.join() !== [...BALLS].sort().join()) {
    wrong++;
    if (wrong <= 15) console.log(`  ✗ Ball-Liste: ${keys.join(', ')}`);
    return;
  }
  for (const key of BALLS) {
    let expected = 1;
    if (key !== 'master-ball') {
      const q = captureParams(s.catchRate, ballMod(key, c, types, level), max, cur, c.status, !!c.darkGrass, c.dexCaught || 0);
      expected = probability(q);
      if (params.length < 400 && q.shakeThreshold !== null && expected > 0.05 && expected < 0.95 && q.critThreshold > 0) params.push(q);
    }
    checked++;
    if (Math.abs(expected - core[i][key]) > 1e-12) {
      wrong++;
      if (wrong <= 15) console.log(`  ✗ ${s.de} Lv${c.level} ${c.hp}% ${c.status} ${key} Gras ${!!c.darkGrass} Arten ${c.dexCaught}: `
        + `Spiel ${expected}, Kern ${core[i][key]}`);
    }
  }
});
console.log(`${checked} Ball-Chancen in ${cases.length} Lagen geprüft, ${wrong} abweichend`);

// ── Monte Carlo: Spielablauf mit Zufall gegen die Formel ──
let s32 = 987654321;
const rng = n => {
  s32 ^= s32 << 13; s32 >>>= 0; s32 ^= s32 >>> 17; s32 ^= s32 << 5; s32 >>>= 0;
  return s32 % n;
};
let mcBad = 0;
const N = 200000;
for (const q of params.filter((_, i) => i % 40 === 0)) {
  let hits = 0;
  for (let i = 0; i < N; i++) if (simulate(q, rng)) hits++;
  const p = probability(q), sim = hits / N, sigma = Math.sqrt(p * (1 - p) / N);
  if (Math.abs(sim - p) > 5 * sigma) {
    mcBad++;
    console.log(`  ✗ Monte Carlo: Formel ${p.toFixed(4)}, Spielablauf ${sim.toFixed(4)}`);
  }
}
console.log(`Monte Carlo: ${params.filter((_, i) => i % 40 === 0).length} Lagen × ${N} Würfe, ${mcBad} abweichend`);
process.exitCode = wrong || mcBad ? 1 : 0;
