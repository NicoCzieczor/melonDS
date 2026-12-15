#!/usr/bin/env node
/*
 * PokéHub Emu – prüft das Lesen von Schwarz-2-/Weiß-2-Spielständen (core/pk4 im Gen-5-Format, core/save_b2w2) und
 * Omega-Rubin-/Alpha-Saphir-Spielständen („main“, Gen 6, core/save_oras; ORAS Phase 3) gegen PKHeX.Core
 * (S2/W2 Phase 3). Referenz ist PKHeX selbst, über das kleine C#-Programm
 * tools/pokehub/pkhex-dump (NuGet-Paket PKHeX.Core). Verglichen werden Trainer, Team, alle 720 Box-Plätze, Boxnamen
 * und die Pension Feld für Feld.
 *
 * Aufruf (aus dem Repo-Ordner, nach dem Bauen von nuzlocke_check):
 *   node tools/pokehub/check-save5.mjs <datei.sav | main> …
 *   node tools/pokehub/check-save5.mjs --random 20 [--seed 1] <vorlage.sav | main>
 *     20 Spielstände aus der Vorlage: PKHeX füllt Team, alle Boxen und die Pension mit Zufalls-Pokémon (alle Felder
 *     zufällig, Formen, Eier, Shinys, Orte aus allen Bereichen, Namen mit ♂/♀ und Umlauten), speichert mit gültigen
 *     Prüfsummen, liest neu – unser Kern liest dieselbe Datei.
 *
 * .NET: Ohne installiertes SDK reicht ein Ordner (README): DOTNET=<…/dotnet.exe>, Standard C:/dev/pokehub/cache/dotnet.
 * pkhex-dump wird beim ersten Aufruf gebaut (nach C:/dev/pokehub/cache/pkhex-dump-bin, PKHEX_DUMP_DIR ändert das).
 */
import { execFileSync } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';

const argv = process.argv.slice(2);
const opt = (name) => { const i = argv.indexOf(name); return i < 0 ? null : argv.splice(i, 2)[1]; };
const randomCount = Number(opt('--random') || 0);
const seed = Number(opt('--seed') || 1);
const files = randomCount ? [] : argv;
const template = randomCount ? argv[0] : null;
if (randomCount && !template) { console.error('--random braucht eine Vorlage (.sav)'); process.exit(2); }
if (!files.length && !randomCount) { console.error('Keine Datei angegeben'); process.exit(2); }

const DATA = { b2w2: 'src/nuzlocke/data/b2w2-original.json', oras: 'src/nuzlocke/data/oras-original.json' };
const CHECK = fs.existsSync('build/nuzlocke_check.exe') ? 'build/nuzlocke_check.exe' : 'build/nuzlocke_check';
const DOTNET = process.env.DOTNET || 'C:/dev/pokehub/cache/dotnet/dotnet.exe';
const DUMP_DIR = process.env.PKHEX_DUMP_DIR || 'C:/dev/pokehub/cache/pkhex-dump-bin';
const DUMP = path.join(DUMP_DIR, 'pkhex-dump.dll');
// Der MSYS2-Build braucht libstdc++ & Co. aus MSYS2 – in PowerShell/cmd stehen die nicht im PATH
const MSYS_BIN = 'C:\\msys64\\ucrt64\\bin';
const env = { ...process.env, PATH: `${process.env.PATH}${path.delimiter}${MSYS_BIN}`,
  DOTNET_CLI_TELEMETRY_OPTOUT: '1', DOTNET_NOLOGO: '1' };

if (!fs.existsSync(DUMP) || fs.statSync(DUMP).mtimeMs < fs.statSync('tools/pokehub/pkhex-dump/Program.cs').mtimeMs) {
  console.log('Baue pkhex-dump …');
  execFileSync(DOTNET, ['build', 'tools/pokehub/pkhex-dump', '-c', 'Release', '-o', DUMP_DIR], { env, stdio: 'inherit' });
}

const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'check-save5-'));
const pkhex = (...args) => execFileSync(DOTNET, [DUMP, ...args], { env, stdio: ['ignore', 'inherit', 'inherit'] });
const ours = (file, game) => JSON.parse(execFileSync(CHECK, [DATA[game], 'sav', file], { env, maxBuffer: 64 << 20 }).toString());

// ── Vergleich ──
let diffs = [], monCount = 0, fieldCount = 0;
const eq = (a, b) => JSON.stringify(a) === JSON.stringify(b);
const report = (where, field, a, b) => { if (diffs.length < 40) diffs.push(`${where} ${field}: wir ${JSON.stringify(a)} ≠ PKHeX ${JSON.stringify(b)}`); else diffs.length++; };
const same = (where, field, a, b) => { fieldCount++; if (!eq(a, b)) report(where, field, a, b); };

// Gen-5-Ballnummer → Item (wie ballItemGen5 im Kern, Reihenfolge PKHeX Ball.cs; Items laut b2w2-original.json)
const ballItem = (b) => (b >= 1 && b <= 16 ? b : b >= 17 && b <= 24 ? 492 + b - 17 : b === 25 ? 576 : 0);
const date = (d) => (d[0] ? [2000 + d[0], d[1], d[2]] : null);

function compareMon(where, a, b) {
  monCount++;
  if (!a || !b) { same(where, 'vorhanden', !!a, !!b); return; }
  for (const f of ['key', 'pid', 'species', 'form', 'item', 'tid', 'sid', 'exp', 'friendship', 'ability', 'hiddenAbility',
    'language', 'ev', 'iv', 'moves', 'pp', 'ppUps', 'fateful', 'gender', 'nickname', 'version', 'otName', 'otGender',
    'eggLocation', 'metLocation', 'metLevel', 'pokerus', 'nature', 'level', 'shiny', 'hp', 'stats'])
    same(where, f, a[f], b[f]);
  same(where, 'egg', a.isEgg, b.egg);
  same(where, 'nicknamed', a.isNicknamed, b.nicknamed);
  same(where, 'eggDate', a.eggDate, date(b.eggDate));
  same(where, 'metDate', a.metDate, date(b.metDate));
  same(where, 'ball', a.ball, ballItem(b.ball));
  same(where, 'hiddenPower.type', a.hiddenPower.type, b.hpType + 1);   // unsere Typ-Nummern: 1 Kampf … 16 Unlicht
  if (b.inParty) same(where, 'status', a.status, b.status);
}

function compare(label, o, p) {
  const t = o.trainer, u = p.trainer;
  same(label, 'Spiel', o.game, p.game);
  for (const f of ['name', 'tid', 'sid', 'gender', 'language', 'money', 'rival']) same(label, `trainer.${f}`, t[f], u[f]);
  same(label, 'trainer.badges', t.badges, [...Array(8)].map((_, i) => ((u.badgeBits >> i) & 1) === 1));
  same(label, 'trainer.playTime', [t.playTime.h, t.playTime.m, t.playTime.s], u.playTime);
  same(label, 'currentBox', o.currentBox, p.currentBox);
  same(label, 'Team-Anzahl', o.party.length, p.party.length);
  p.party.forEach((m, i) => compareMon(`${label} Team ${i + 1}`, o.party[i], m));
  same(label, 'Boxen', o.boxes.length, p.boxes.length);
  p.boxes.forEach((bx, b) => {
    const ob = o.boxes[b] || { slots: [] };
    same(`${label} Box ${b + 1}`, 'name', ob.name, bx.name);
    same(`${label} Box ${b + 1}`, 'wallpaper', ob.wallpaper, bx.wallpaper);
    bx.mons.forEach((m, s) => {
      if (!m && !ob.slots[s]) return;
      compareMon(`${label} Box ${b + 1}/${s + 1}`, ob.slots[s], m);
    });
  });
  same(label, 'Pension-Anzahl', o.daycare.length, p.daycare.length);
  p.daycare.forEach((d, i) => {
    compareMon(`${label} Pension ${i + 1}`, o.daycare[i], d.mon);
    if (o.daycare[i]) same(`${label} Pension ${i + 1}`, 'gainedExp', o.daycare[i].daycareExp, d.gainedExp);
  });
  same(label, 'kaputte Plätze', o.badSlots, []);
  same(label, 'Prüfsummen gültig', o.checksums.valid, p.checksumsValid);
}

if (randomCount) {
  for (let i = 0; i < randomCount; i++) {
    const sav = path.join(tmp, `zufall-${i}.sav`), json = path.join(tmp, `zufall-${i}.json`);
    pkhex('random', template, sav, json, String(seed + i));
    const p = JSON.parse(fs.readFileSync(json, 'utf8'));
    compare(`Zufall ${seed + i}`, ours(sav, p.game), p);
  }
} else {
  for (const file of files) {
    const json = path.join(tmp, `${path.basename(file)}.json`);
    pkhex('dump', file, json);
    const p = JSON.parse(fs.readFileSync(json, 'utf8'));
    compare(path.basename(file), ours(file, p.game), p);
  }
}
fs.rmSync(tmp, { recursive: true, force: true });

console.log(`${monCount} Pokémon, ${fieldCount} Felder verglichen – ${diffs.length} Abweichungen`);
for (const d of diffs.slice(0, 40)) console.log('  ' + d);
process.exit(diffs.length ? 1 : 0);
