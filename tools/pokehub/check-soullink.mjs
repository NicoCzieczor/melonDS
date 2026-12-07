#!/usr/bin/env node
/*
 * PokéHub Emu – prüft die Soul-Link-Paarbildung (core/soul_link) gegen den Hub (SaveViewer/soul-link.js).
 * Zufällige Fälle: zwei Seiten mit Pokémon an wenigen Orten (viele Gleichstände bei Datum/Level), Eier, getauschte,
 * tote, K.O.; Pins (beidseitig, einseitig, auf Unbekannte, ohne Partner, ignoriert) und je Fall eine Pin-Änderung
 * (link, unlink, confirm, ignore, restore). Verglichen werden Paare, Partnerlose mit Grund, Ignorierte, Warnungen und
 * die Pins nach der Änderung – mit dem echten Hub-Code (ohne Festlegungen, die gibt es in der App nicht).
 *
 * Aufruf (aus dem Repo-Ordner, nach dem Bauen von nuzlocke_check):
 *   node tools/pokehub/check-soullink.mjs --hub /c/Users/Cziec/Dateien/PokemonHub-PWA [anzahl=5000] [seed=1]
 */
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { createRequire } from 'node:module';

const require = createRequire(import.meta.url);
const argv = process.argv.slice(2);
const hi = argv.indexOf('--hub');
if (hi < 0) { console.error('Fehlt: --hub <PokemonHub-PWA>'); process.exit(2); }
const HUB = path.resolve(argv.splice(hi, 2)[1]);
const COUNT = Number(argv[0] || 5000);
let seed = Number(argv[1] || 1) >>> 0;

const DATA = 'src/nuzlocke/data/pt-original.json';
const CHECK = fs.existsSync('build/nuzlocke_check.exe') ? 'build/nuzlocke_check.exe' : 'build/nuzlocke_check';
const SoulLink = require(path.join(HUB, 'SaveViewer', 'soul-link.js'));

// ── Zufall (reproduzierbar) ──
const rnd = () => { seed = (seed * 1664525 + 1013904223) >>> 0; return seed / 2 ** 32; };
const pick = (list) => list[Math.floor(rnd() * list.length)];
const int = (lo, hi) => lo + Math.floor(rnd() * (hi - lo + 1));

const LOCS = [16, 16, 17, 18, 20, 20, 22, 0];
const EGG_LOCS = [0, 0, 0, 0, 2000, 3001];
const DATES = [null, [2026, 1, 1], [2026, 1, 2], [2026, 2, 1], [2027, 1, 1]];
const STATUS = ['team', 'team', 'box', 'box', 'daycare', 'dead', 'fainted'];

function makeCase() {
  let pid = int(1, 1000);
  const side = (tid) => Array.from({ length: int(0, 10) }, (_, i) => {
    pid += int(1, 50);
    const traded = rnd() < 0.1;
    const m = {
      pid, tid: traded ? 9 : tid, sid: 0,
      metLocation: pick(LOCS), eggLocation: pick(EGG_LOCS), metLevel: int(1, 4),
      metDate: pick(DATES), eggDate: pick(DATES),
    };
    return { m, key: SoulLink.monKey(m), own: !traded, status: pick(STATUS), order: i };
  });
  const A = side(1), B = side(2);
  const all = A.concat(B).map(e => e.key);
  const keyA = () => (A.length ? pick(A).key : '1-1-0');
  const keyB = () => (B.length ? pick(B).key : '2-2-0');
  const pins = {};
  for (let n = int(0, 4); n > 0; n--) {
    const r = rnd();
    if (r < 0.35) { const a = keyA(), b = keyB(); pins[a] = b; pins[b] = a; }   // beidseitig
    else if (r < 0.5) pins[keyA()] = keyB();                                    // einseitig
    else if (r < 0.6) pins[pick([keyA(), keyB()])] = 'fff-9-9';                 // auf Unbekannte
    else if (r < 0.8) pins[pick([keyA(), keyB()])] = null;                      // ohne Partner
    else pins[pick([keyA(), keyB()])] = 'x';                                    // ignoriert
  }
  const ops = ['link', 'unlink', 'confirm', 'ignore', 'restore'];
  const op = { op: pick(ops), a: keyA(), b: keyB(), key: all.length ? pick(all) : '1-1-0' };
  return { A, B, pins, op };
}

// ── Hub-Ergebnis in die Form von nuzlocke_check bringen ──
function hubResult(c) {
  const r = SoulLink.compute(c.A, c.B, c.pins);
  const unp = (list) => list.map(u => ({ key: u.e.key, reason: u.reason }));
  const warn = (w) => w.type === 'solo'
    ? { type: w.type, side: w.side, key: w.e.key }
    : { type: w.type, side: w.type === 'death' ? w.dead : w.inTeam, a: w.pair.a.key, b: w.pair.b.key };
  const o = c.op;
  const pinsAfter =
    o.op === 'link' ? SoulLink.link(c.pins, r, o.a, o.b)
    : o.op === 'unlink' ? SoulLink.unlink(c.pins, o.a, o.b)
    : o.op === 'confirm' ? SoulLink.confirm(c.pins, o.a, o.b)
    : o.op === 'ignore' ? SoulLink.ignore(c.pins, r, o.key)
    : SoulLink.restore(c.pins, o.key);
  return {
    pairs: r.pairs.map(p => ({ a: p.a.key, b: p.b.key, source: p.source, sure: p.sure, loc: p.loc })),
    unpairedA: unp(r.unpairedA), unpairedB: unp(r.unpairedB),
    ignoredA: r.ignoredA.map(e => e.key), ignoredB: r.ignoredB.map(e => e.key),
    warnings: r.warnings.map(warn),
    pinsAfter,
  };
}

const toCpp = (e) => ({
  key: e.key, own: e.own, status: e.status, order: e.order, met: e.m.metLocation, eggMet: e.m.eggLocation,
  metLevel: e.m.metLevel, metDate: e.m.metDate, eggDate: e.m.eggDate,
});

const canon = (v) => v && typeof v === 'object' && !Array.isArray(v)
  ? Object.fromEntries(Object.keys(v).sort().map(k => [k, canon(v[k])])) : Array.isArray(v) ? v.map(canon) : v;

const cases = Array.from({ length: COUNT }, makeCase);
const file = path.join(os.tmpdir(), `soullink-cases-${process.pid}.json`);
fs.writeFileSync(file, JSON.stringify(cases.map(c => ({ A: c.A.map(toCpp), B: c.B.map(toCpp), pins: c.pins, op: c.op }))));
const cpp = JSON.parse(execFileSync(CHECK, [DATA, 'soullink', file], { maxBuffer: 512 * 1024 * 1024 }).toString());
fs.unlinkSync(file);

let bad = 0, pairs = 0, manual = 0, check = 0, warnings = 0;
const reasons = {};
cases.forEach((c, i) => {
  const h = hubResult(c);
  pairs += h.pairs.length;
  manual += h.pairs.filter(p => p.source === 'manual').length;
  check += h.pairs.filter(p => !p.sure).length;
  warnings += h.warnings.length;
  [...h.unpairedA, ...h.unpairedB].forEach(u => { reasons[u.reason] = (reasons[u.reason] || 0) + 1; });
  const a = JSON.stringify(canon(cpp[i])), b = JSON.stringify(canon(h));
  if (a !== b) {
    if (bad < 5) console.log(`Fall ${i}:\n  C++ ${a}\n  Hub ${b}\n  Eingabe ${JSON.stringify({ A: c.A.map(toCpp), B: c.B.map(toCpp), pins: c.pins, op: c.op })}`);
    bad++;
  }
});
console.log(`${COUNT} Fälle: ${pairs} Paare (${manual} manuell, ${check} zu prüfen), ${warnings} Warnungen, Partnerlose ${JSON.stringify(reasons)}`);
console.log(bad ? `FEHLER: ${bad} Abweichungen` : '0 Abweichungen');
process.exit(bad ? 1 : 0);
