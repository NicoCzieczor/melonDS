#!/usr/bin/env node
/*
 * PokéHub Emu – prüft das Lesen von Spielständen (core/pk4, core/save_block) gegen den Hub (SaveViewer/pt-save.js).
 * Beide lesen dieselbe Datei; verglichen werden Trainer, Team, alle 540 Box-Plätze und die Pension Feld für Feld,
 * dazu Schlüssel (SoulLink.monKey) und Ortsnamen (HubSave.locName) aus dem echten Hub-Code.
 *
 * Aufruf (aus dem Repo-Ordner, nach dem Bauen von nuzlocke_check):
 *   node tools/pokehub/check-save.mjs --hub /c/Users/Cziec/Dateien/PokemonHub-PWA <datei.sav> …
 *   node tools/pokehub/check-save.mjs --hub … --ram fixtures/<dump>.bin 0x27E390
 *     RAM-Dump: General-Block an der Stelle, Storage direkt dahinter (CLAUDE.md 8.3). Der Hub liest daraus eine
 *     nachgebaute .sav (beide Blöcke vorne, zweite Hälfte leer), nuzlocke_check direkt den Dump an der Stelle.
 *   node tools/pokehub/check-save.mjs --hub … --random 20 <vorlage.sav>
 *     20 Spielstände aus der Vorlage mit Zufalls-Pokémon in Team, Boxen und Pension (alle Felder zufällig, Formen,
 *     Eier, kaputte und leere Plätze, Orte aus allen drei Bereichen) – verschlüsselt mit Hub PtSave.encryptPK4.
 */
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import vm from 'node:vm';
import { createRequire } from 'node:module';

const require = createRequire(import.meta.url);
const argv = process.argv.slice(2);
const opt = (name) => { const i = argv.indexOf(name); return i < 0 ? null : argv.splice(i, 2)[1]; };
const hubDir = opt('--hub');
if (!hubDir) { console.error('Fehlt: --hub <PokemonHub-PWA>'); process.exit(2); }
const HUB = path.resolve(hubDir);
let ram = null;
const ri = argv.indexOf('--ram');
if (ri >= 0) { ram = { file: argv[ri + 1], offset: Number(argv[ri + 2]) }; argv.splice(ri, 3); }
const randomCount = Number(opt('--random') || 0);
const files = randomCount ? [] : argv;
const template = randomCount ? argv[0] : null;
if (randomCount && !template) { console.error('--random braucht eine Vorlage (.sav)'); process.exit(2); }
if (!files.length && !ram && !randomCount) { console.error('Keine Datei angegeben'); process.exit(2); }

const DATA = 'src/nuzlocke/data/pt-original.json';
const CHECK = fs.existsSync('build/nuzlocke_check.exe') ? 'build/nuzlocke_check.exe' : 'build/nuzlocke_check';

// ── Hub-Code laden ──
const ctx = { window: {} };
vm.createContext(ctx);
vm.runInContext(fs.readFileSync(path.join(HUB, 'SaveViewer', 'data-pt.js'), 'utf8'), ctx);
const D = ctx.window.PT_DATA;
const PtSave = require(path.join(HUB, 'SaveViewer', 'pt-save.js'));
const cut = (file, from, to) => {
  const src = fs.readFileSync(path.join(HUB, file), 'utf8');
  const a = src.indexOf(from), b = src.indexOf(to, a);
  if (a < 0 || b < 0) throw new Error(`Hub-Code nicht gefunden: ${file} ${from}`);
  return src.slice(a, b);
};
const fn = {};
vm.createContext(fn);
vm.runInContext(cut('SaveViewer/soul-link.js', 'function monKey', 'function encounterLocation') +
  cut('SaveViewer/hub-save.js', 'function locName', 'root.HubSave') + 'this.monKey = monKey; this.locName = locName;', fn);

// ── Vergleich ──
const MON_SKIP = new Set(['where', 'growth', 'types', 'base']);   // nur im Hub, für den Vergleich ohne Belang
let diffs = [], monCount = 0, fieldCount = 0;
// Objekt-Schlüssel sortiert (nlohmann::json gibt sie alphabetisch aus)
const canon = (v) => v && typeof v === 'object' && !Array.isArray(v)
  ? Object.fromEntries(Object.keys(v).sort().map(k => [k, canon(v[k])])) : Array.isArray(v) ? v.map(canon) : v;
const same = (a, b) => JSON.stringify(canon(a ?? null)) === JSON.stringify(canon(b ?? null));
function cmp(where, a, b) { fieldCount++; if (!same(a, b)) diffs.push(`${where}: C++ ${JSON.stringify(a)} ≠ Hub ${JSON.stringify(b)}`); }
function cmpMon(where, c, h) {
  if (!c || !h) { cmp(where, c ? 'Pokémon' : null, h ? 'Pokémon' : null); return; }
  monCount++;
  for (const k of Object.keys(h)) if (!MON_SKIP.has(k)) cmp(`${where}.${k}`, c[k], h[k]);
  cmp(`${where}.key`, c.key, fn.monKey(h));
  cmp(`${where}.metName`, c.metName, fn.locName(D, 'de', h.metLocation));
  cmp(`${where}.eggName`, c.eggName, fn.locName(D, 'de', h.eggLocation));
}

function compare(label, cpp, hub) {
  diffs = []; monCount = 0; fieldCount = 0;
  if (!hub.ok) { console.log(`${label}: Hub kann die Datei nicht lesen (${hub.error})`); return 1; }
  for (const k of ['name', 'tid', 'sid', 'money', 'gender', 'language', 'badges', 'badgeCount', 'gameClear', 'nationalDex', 'coins', 'playTime', 'rival'])
    cmp(`trainer.${k}`, cpp.trainer[k], hub.trainer[k]);
  cmp('currentBox', cpp.currentBox, hub.currentBox);
  cmp('party.length', cpp.party.length, hub.party.length);
  hub.party.forEach((m, i) => cmpMon(`party[${i}]`, cpp.party[i], m));
  cmp('boxes.length', cpp.boxes.length, hub.boxes.length);
  hub.boxes.forEach((b, i) => {
    cmp(`box[${i}].name`, cpp.boxes[i].name, b.name);
    cmp(`box[${i}].wallpaper`, cpp.boxes[i].wallpaper, b.wallpaper);
    b.slots.forEach((m, s) => cmpMon(`box[${i}][${s}]`, cpp.boxes[i].slots[s], m));
  });
  cmp('daycare.length', cpp.daycare.length, hub.daycare.length);
  hub.daycare.forEach((m, i) => cmpMon(`daycare[${i}]`, cpp.daycare[i], m));
  // Kaputte Pensions-Plätze meldet nur nuzlocke-core (der Hub übergeht sie stillschweigend)
  cmp('badSlots', cpp.badSlots.filter(b => b.area !== 'daycare').map(b => [b.area, b.area === 'box' ? b.box : undefined, b.slot]),
    hub.badSlots.map(w => [w.area, w.box, w.slot]));
  if (cpp.checksums) cmp('checksums', cpp.checksums, hub.checksums);

  const t = hub.trainer;
  console.log(`${label}: ${t.name} (ID ${t.tid}), ${hub.party.length} im Team, ` +
    `${hub.boxes.reduce((n, b) => n + b.slots.filter(Boolean).length, 0)} in Boxen, ${hub.daycare.length} in der Pension`);
  console.log(`  ${monCount} Pokémon, ${fieldCount} Felder verglichen → ${diffs.length} Abweichungen`);
  diffs.slice(0, 25).forEach(d => console.log('   - ' + d));
  if (diffs.length > 25) console.log(`   … und ${diffs.length - 25} weitere`);
  return diffs.length ? 1 : 0;
}

const run = (...args) => JSON.parse(execFileSync(CHECK, [DATA, 'sav', ...args], { maxBuffer: 64 << 20 }).toString());
let failed = 0;
for (const f of files) failed |= compare(path.basename(f), run(f), PtSave.parse(fs.readFileSync(f), D));
if (ram) {
  const bytes = fs.readFileSync(ram.file);
  const GEN = 0xCF2C, STO = 0x121E4;
  const sav = Buffer.alloc(0x80000);
  bytes.copy(sav, 0, ram.offset, ram.offset + GEN + STO);
  const cpp = run(ram.file, '0x' + ram.offset.toString(16));
  failed |= compare(`${path.basename(ram.file)} @0x${ram.offset.toString(16).toUpperCase()}`, cpp, PtSave.parse(sav, D));
}

// ── Zufalls-Spielstände ──
if (randomCount) {
  let seed = 20261203;
  const rnd = () => { seed = (Math.imul(seed, 1103515245) + 12345) >>> 0; return seed / 4294967296; };
  const int = (n) => Math.floor(rnd() * n);
  const pick = (...xs) => xs[int(xs.length)];
  const data = JSON.parse(fs.readFileSync(DATA, 'utf8'));
  const put16 = (b, o, v) => { b[o] = v & 0xFF; b[o + 1] = (v >>> 8) & 0xFF; };
  const put32 = (b, o, v) => { put16(b, o, v & 0xFFFF); put16(b, o + 2, v >>> 16); };
  const text = (b, o, maxBytes) => {
    const n = int(maxBytes / 2 + 1);
    for (let i = 0; i < maxBytes; i += 2) put16(b, o + i, i / 2 < n ? 1 + int(520) : (i / 2 === n ? pick(0xFFFF, 0) : int(0x10000)));
  };
  const location = () => pick(0, 0, int(240), 2000 + int(16), 3000 + int(80), int(0x10000));
  // Entschlüsseltes Pokémon (236 Byte) mit zufälligen Feldern
  function randomMon() {
    const d = new Uint8Array(236);
    for (let i = 0; i < 236; i++) d[i] = int(256);
    put32(d, 0, int(0x100000000));
    put16(d, 4, 0);
    const species = pick(1 + int(493), 1 + int(493), 1 + int(493), pick(201, 351, 386, 412, 413, 421, 422, 479, 487, 492, 493, 292), pick(0, 494 + int(100)));
    put16(d, 0x08, species);
    put16(d, 0x0A, int(470));
    put32(d, 0x10, pick(int(1700000), int(100), int(0x100000000)));
    for (let k = 0; k < 4; k++) put16(d, 0x28 + k * 2, pick(0, 1 + int(467)));
    const forms = (data.species[species] && data.species[species].forms) || [];
    d[0x40] = (d[0x40] & 7) | ((forms.length && rnd() < 0.7 ? int(forms.length + 1) : int(32)) << 3);
    put16(d, 0x44, location()); put16(d, 0x46, location()); put16(d, 0x7E, location()); put16(d, 0x80, location());
    text(d, 0x48, 22); text(d, 0x68, 16);
    if (rnd() < 0.3) d[0x78] = 0;
    if (rnd() < 0.2) d[0x7B] = 0;
    d[0x8C] = pick(1 + int(100), int(256));
    put16(d, 0x8E, int(1000));
    for (let i = 0; i < 6; i++) put16(d, 0x90 + i * 2, pick(1 + int(999), int(0x10000)));
    if (rnd() < 0.1) put16(d, 0x90, 0);
    return d;
  }
  function encrypted(size) {
    const e = PtSave.encryptPK4(randomMon()).subarray(0, size);
    if (rnd() < 0.05) e[8 + int(size - 8)] ^= 1 + int(255);    // kaputt
    return e;
  }
  const tpl = fs.readFileSync(template);
  const tmp = path.join(path.dirname(CHECK), `pokehub-random-${process.pid}.sav`);
  let total = 0;
  try {
    for (let n = 0; n < randomCount; n++) {
      const buf = Buffer.from(tpl);
      const g = PtSave.generalBlock(buf), s = PtSave.storageBlock(buf), L = PtSave.LAYOUTS.pt;
      const G = g.offset, S = s.offset, b = g.bytes;
      for (let i = 0; i < 0x26; i++) b[G + 0x68 + i] = int(256);                 // Trainer (Name, ID, Orden, Spielzeit …)
      text(b, G + 0x68, 16); text(b, G + L.rival, L.rivalBytes);
      b[G + L.party - 4] = pick(int(7), int(256));
      for (let p = 0; p < 6; p++) b.set(rnd() < 0.1 ? new Uint8Array(236) : encrypted(236), G + L.party + p * 236);
      for (let dc = 0; dc < 2; dc++) {
        const at = G + L.daycare + dc * 236;
        b.set(rnd() < 0.3 ? new Uint8Array(236) : encrypted(136), at);
        put32(b, at + 232, int(0x100000));
      }
      b[S] = int(18);
      for (let bx = 0; bx < 18; bx++) {
        text(b, S + L.boxNames + bx * 40, 40);
        b[S + L.wallpapers + bx] = int(256);
        for (let sl = 0; sl < 30; sl++) b.set(rnd() < 0.4 ? new Uint8Array(136) : encrypted(136), S + PtSave.boxOffset(L, bx, sl));
      }
      PtSave.writeChecksum(b, G, L.generalSize, L.footer);
      PtSave.writeChecksum(b, S, L.storageSize, L.footer);
      fs.writeFileSync(tmp, buf);
      const r = compare(`Zufall ${n + 1}`, run(tmp), PtSave.parse(buf, D));
      failed |= r;
      total += monCount;
    }
  } finally { fs.rmSync(tmp, { force: true }); }
  console.log(`Zufall gesamt: ${randomCount} Spielstände, ${total} Pokémon`);
}
process.exit(failed);
