#!/usr/bin/env node
/*
 * PokéHub Emu – Duo-Testpartner: lässt den echten Duo-Client (core/duo_client über `nuzlocke_check … duo-pipe`)
 * gegen das Supabase des Hubs laufen. Node macht nur das Netz (fetch + WebSocket), das Protokoll ist derselbe C++-Code
 * wie in den Apps. Gedacht als zweiter Spieler zum Testen der Android-/Windows-App ohne zweites Gerät.
 *
 * Aufruf (aus dem Repo-Ordner, nach dem Bauen von nuzlocke_check, Node 22+):
 *   node tools/pokehub/duo-partner.mjs --create [Optionen]          neue Session (Spieler 1), Code wird angezeigt
 *   node tools/pokehub/duo-partner.mjs --join <CODE> [Optionen]     beitreten
 *   node tools/pokehub/duo-partner.mjs --store <datei.json>          Session aus der Datei fortsetzen
 * Optionen:
 *   --sav <datei.sav>   eigene Seite aus diesem Spielstand (Team, Boxen, Pension)
 *   --data <datei>      Spieldaten (Standard Platin); S2/W2: src/nuzlocke/data/b2w2-original.json#white2 – dann ist
 *                       --sav ein S2/W2-Spielstand
 *   --store <datei>     Anmeldung + Session merken (sonst nur im Speicher)
 *   --battle            Kampf spielen: Team-Platz 1 verliert alle 2 s KP, nach K.O. wird geheilt
 *   --other             als anderer Trainer „Testpartner“ auftreten (eigene Fänge bekommen andere Schlüssel) – nötig,
 *                       wenn App und Testpartner denselben Spielstand benutzen, sonst klappt keine Paarbildung
 *   --demo              setzt zusätzlich ein eigenes Hoenn-Team ein (Gewaldro, Brutalanda, Magnayen, Pelipper,
 *                       Stolloss, Guardevoir) statt des geklonten Spielstand-Teams (schließt --other ein)
 *   --seconds <n>       nach n Sekunden beenden · --leave: vorher die Session verlassen
 * Während es läuft (Eingabe + Enter, Platz 1–6 im Team): hit <platz> <schaden> · hp <platz> <kp> · faint <platz> · heal
 *   dead <platz> (tot) · revive <platz> (Tod zurück) · box <platz> (in die Box) · release <platz> (freilassen)
 *   block <nr> (Art als gesperrt melden, Phase 8)
 *   shiny <platz> · leave · quit. Soul-Link-Tod wie in der App: stirbt beim Partner ein verknüpftes Pokémon, stirbt
 *   das eigene automatisch mit (und lebt wieder mit).
 */
import { spawn } from 'node:child_process';
import fs from 'node:fs';
import readline from 'node:readline';

const argv = process.argv.slice(2);
const opt = (name, hasValue = true) => {
  const i = argv.indexOf(name);
  if (i < 0) return undefined;
  return hasValue ? argv[i + 1] : true;
};
const CHECK = fs.existsSync('build/nuzlocke_check.exe') ? 'build/nuzlocke_check.exe' : 'build/nuzlocke_check';
const DATA = opt('--data') || 'src/nuzlocke/data/pt-original.json';
const store = opt('--store') || '-';
const sav = opt('--sav');
const joinCode = opt('--join');
const create = opt('--create', false);
const battle = opt('--battle', false);
const demo = opt('--demo', false);
const other = opt('--other', false) || demo;
const seconds = Number(opt('--seconds') || 0);
const leaveAtEnd = opt('--leave', false);
if (!create && !joinCode && store === '-') {
  console.error('Aufruf: --create | --join <CODE> | --store <datei> (siehe Kopf der Datei)');
  process.exit(2);
}

const start = Date.now();
const stamp = () => `[${((Date.now() - start) / 1000).toFixed(1).padStart(6)} s]`;
if (!fs.existsSync(CHECK) || !fs.existsSync(DATA.split('#')[0])) {
  console.error(`${CHECK} oder ${DATA} fehlt – im Ordner melonDS starten (cd C:\\dev\\pokehub\\melonDS) und vorher bauen.`);
  process.exit(2);
}
// Der MSYS2-Build braucht libstdc++ & Co. aus MSYS2 – in PowerShell/cmd stehen die nicht im PATH
const env = { ...process.env };
const MSYS_BIN = 'C:\\msys64\\ucrt64\\bin';
if (process.platform === 'win32' && fs.existsSync(MSYS_BIN)) {
  const key = Object.keys(env).find(k => k.toLowerCase() === 'path') || 'Path';
  env[key] = MSYS_BIN + ';' + (env[key] || '');
}
const child = spawn(CHECK, [DATA, 'duo-pipe', store, ...(sav ? [sav] : [])], { stdio: ['pipe', 'pipe', 'inherit'], env });
let started = false;
const send = (obj) => { if (child.stdin.writable) child.stdin.write(JSON.stringify(obj) + '\n'); };

// ── Netz ──
const sockets = new Map();
async function http(a) {
  let status = 0, body = '';
  try {
    const res = await fetch(a.url, {
      method: a.method,
      headers: Object.fromEntries(a.headers),
      body: a.body || undefined,
      signal: AbortSignal.timeout(15000),
    });
    status = res.status;
    body = await res.text();
  } catch (e) {
    console.log(stamp(), 'HTTP-Fehler', a.method, a.url.replace(/\?.*/, ''), e.message);
  }
  if (status >= 400) console.log(stamp(), 'HTTP', status, a.url.replace(/apikey=[^&]+/, 'apikey=…'), body.slice(0, 200));
  send({ t: 'http', id: a.id, status, body });
}
function wsOpen(a) {
  const ws = new WebSocket(a.url);
  let closed = false;
  const gone = () => { if (!closed) { closed = true; sockets.delete(a.conn); send({ t: 'wsClosed', conn: a.conn }); } };
  sockets.set(a.conn, ws);
  ws.onopen = () => send({ t: 'wsOpened', conn: a.conn });
  ws.onmessage = (ev) => send({ t: 'wsMsg', conn: a.conn, text: String(ev.data) });
  ws.onclose = gone;
  ws.onerror = gone;
}

// ── Ausgabe des Clients ──
let lastStatus = '', codeShown = '';
const rl = readline.createInterface({ input: child.stdout });
rl.on('line', (line) => {
  started = true;
  let a;
  try { a = JSON.parse(line); } catch { console.log(line); return; }
  switch (a.a) {
    case 'http': http(a); break;
    case 'wsOpen': wsOpen(a); break;
    case 'wsSend': { const ws = sockets.get(a.conn); if (ws?.readyState === 1) ws.send(a.text); break; }
    case 'wsClose': { const ws = sockets.get(a.conn); sockets.delete(a.conn); ws?.close(); break; }
    case 'log': console.log(stamp(), a.text); break;
    case 'status': {
      const s = a.status;
      if (s.code && s.code !== codeShown) {
        codeShown = s.code;
        console.log(`\n   CODE: ${s.code}   (Spieler ${s.slot})\n`);
      }
      const sides = a.sides.map((x, i) => x ? `${i + 1}: ${x.name} (${x.mons}) [${x.team.join(', ')}]` : `${i + 1}: –`).join(' · ');
      const live = a.partnerLive ? ' · Partner live: ' + a.partnerLive.party.map(m => `${m.hp}/${m.maxHp}`).join(' ') + (a.partnerLive.battle ? ' (Kampf)' : '') : '';
      const text = `${s.state}${s.busy ? ' ' + s.busy : ''}${s.error ? ' FEHLER ' + s.error : ''} · Partner ${s.partnerOnline ? 'online' : 'offline'}`
        + `${s.pending ? ' · ungespeichert' : ''} · Paare ${a.pairs} · Pins ${a.pins}\n           ${sides}${live}`;
      if (text !== lastStatus) { lastStatus = text; console.log(stamp(), text); }
      break;
    }
    default: console.log(line);
  }
});
child.on('error', (e) => { console.error(`${CHECK} startet nicht: ${e.message}`); process.exit(1); });
child.on('exit', (code) => {
  for (const ws of sockets.values()) ws.close();
  if (!started && code) {
    console.error(`${CHECK} ist sofort abgebrochen (Code 0x${(code >>> 0).toString(16)}).`
      + ` Fehlen DLLs? Dann aus Git Bash starten oder ${MSYS_BIN} in den PATH nehmen.`);
  }
  process.exit(code ?? 0);
});

// ── Takt + Befehle ──
if (other) send({ t: 'as', name: 'Testpartner', tid: 11111, sid: 22222 });
if (demo) send({ t: 'demo' });
send({ t: 'tick', now: Date.now() });
if (create) send({ t: 'create' });
else if (joinCode) send({ t: 'join', code: joinCode });
const timer = setInterval(() => send({ t: 'tick', now: Date.now() }), 250);

let hits = 0;
const battleTimer = battle ? setInterval(() => {
  if (hits++ % 6 === 5) send({ t: 'heal' });
  else send({ t: 'hit', slot: 0, dmg: 9 });
}, 2000) : null;

function quit(leave) {
  clearInterval(battleTimer);
  if (leave) send({ t: 'leave' });
  setTimeout(() => { clearInterval(timer); send({ t: 'quit' }); }, leave ? 1500 : 200);
}
if (seconds > 0) setTimeout(() => quit(leaveAtEnd), seconds * 1000);

readline.createInterface({ input: process.stdin }).on('line', (line) => {
  const [cmd, x, y] = line.trim().split(/\s+/);
  const slot = Math.max(0, (Number(x) || 1) - 1);   // Eingabe Platz 1–6, intern 0–5
  if (cmd === 'hit') send({ t: 'hit', slot, dmg: Number(y) || 5 });
  else if (cmd === 'hp') send({ t: 'hp', slot, hp: Number(y) || 0 });
  else if (['faint', 'dead', 'revive', 'box', 'release', 'shiny'].includes(cmd)) send({ t: cmd, slot });
  else if (cmd === 'heal') send({ t: 'heal' });
  else if (cmd === 'block') send({ t: 'block', species: Number(x) || 0 });
  else if (cmd === 'leave') send({ t: 'leave' });
  else if (cmd === 'quit') quit(false);
  else if (cmd) console.log('Befehle (Platz 1–6): hit <platz> <schaden> · hp <platz> <kp> · faint <platz> · heal · '
    + 'dead <platz> · revive <platz> · box <platz> · release <platz> · shiny <platz> · block <nr> · leave · quit');
});
process.on('SIGINT', () => quit(false));
