#!/usr/bin/env node
/*
 * PokéHub Emu – prüft die Typ-Effektivität aus nuzlocke-core gegen den Hub (DamageCalc/mechanics.js, Gen 4).
 * Alle Kombinationen: 17 Angriffstypen × 17 × (kein/17) Verteidigertypen.
 *
 * Aufruf (aus dem Repo-Ordner, nach dem Bauen):
 *   node tools/pokehub/check-types.mjs --hub /c/Users/Cziec/Dateien/PokemonHub-PWA
 * Erwartet build/nuzlocke_check.exe; gestartet wird es über scripts/msys.sh (DLLs aus MSYS2).
 */
import { execFileSync } from 'node:child_process';
import { createRequire } from 'node:module';
import path from 'node:path';

const require = createRequire(import.meta.url);
const hubArg = process.argv.indexOf('--hub');
if (hubArg < 0) { console.error('Fehlt: --hub <PokemonHub-PWA>'); process.exit(2); }
const DMG = require(path.join(path.resolve(process.argv[hubArg + 1]), 'DamageCalc', 'mechanics.js'));

const out = execFileSync('bash', ['scripts/msys.sh',
  './build/nuzlocke_check.exe src/nuzlocke/data/pt-original.json types'], { encoding: 'utf8' });
const { types, eff } = JSON.parse(out);

let checked = 0, wrong = 0;
for (let a = 0; a < types.length; a++) {
  for (let d1 = 0; d1 < types.length; d1++) {
    for (let d2 = -1; d2 < types.length; d2++) {
      const defs = d2 < 0 ? [types[d1]] : [types[d1], types[d2]];
      const hub = DMG.product(DMG.typeEffs(types[a], defs, 4));
      const ours = eff[a][d1][d2 + 1];
      checked++;
      if (Math.abs(hub - ours) > 1e-9) {
        wrong++;
        if (wrong <= 20) console.log(`  ✗ ${types[a]} → ${defs.join('/')}: Hub ${hub}, core ${ours}`);
      }
    }
  }
}
console.log(`${checked} Kombinationen geprüft, ${wrong} abweichend`);
process.exit(wrong ? 1 : 0);
