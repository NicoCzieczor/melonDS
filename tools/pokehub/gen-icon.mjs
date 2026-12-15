// PokéHub Emu – App-Symbol erzeugen (Nico, 13.12.2026: Entwurf „7 Spielkarte“ – DS-Modul mit Hub-Ball).
// Neon-Linien im Verlauf des Hub-Logos (gelb → grün → türkis) mit Leuchten auf dunklem Blau.
// Vorher (11.12.): „4d“ Emulator-Fenster im GTA-VI-Verlauf – sah zu sehr nach Instagram aus.
// Eine Quelle für alles:
//   Windows: src/nuzlocke/desktop/icons/app/ → pokehub-emu.svg (Vorlage), pokehub-emu.ico (in der .exe),
//            app-16/32/48/256/384.png (Fenster-Symbol über qrc, 384 = Startbild im Spielfenster)
//   Android (mit --android <Pfad zum Android-Fork>): adaptives Symbol – Hintergrund als Vektor, Vordergrund als PNG je
//            Dichte (Vektoren können kein Leuchten), einfarbig als Vektor – + runde PNGs für Android 7, dazu das
//            Startbild (Splash, Nico 15.12.2026: statt der melonDS-Melone): Symbol ohne Kachel auf dunklem Blau
// Aufruf (aus dem Desktop-Fork): node tools/pokehub/gen-icon.mjs [--android ../melonDS-android] [--preview <ordner>]
// Braucht rsvg-convert aus MSYS2 (C:\msys64\ucrt64\bin).

import { execFileSync } from 'node:child_process';
import { mkdirSync, writeFileSync, readFileSync, rmSync, mkdtempSync, existsSync } from 'node:fs';
import { join, dirname, resolve } from 'node:path';
import { tmpdir } from 'node:os';
import { fileURLToPath } from 'node:url';

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), '../..');
const RSVG = process.platform === 'win32' ? 'C:\\msys64\\ucrt64\\bin\\rsvg-convert.exe' : 'rsvg-convert';

// ---- Entwurf (Einheiten: 512 × 512) ----
const BACKGROUND = [[0, '#25496e'], [0.55, '#161b3f'], [1, '#433a2a']];   // schräg, oben links → unten rechts
const NEON = [[0, '#ffd60a'], [0.5, '#a5dd7a'], [1, '#4dd5ff']];          // Hub-Logo
const NEON_LINE = { x1: 90, y1: 90, x2: 430, y2: 420 };
const DARK = '#12142e';
const GLOW = { blur: 9, alpha: 0.65 };
const CARD = 'M144 84H330L368 122V410Q368 428 350 428H162Q144 428 144 410Z';   // Modul, Ecke oben rechts abgeschrägt
const CONTACTS = { xs: [186, 210, 234, 258, 282], y1: 108, y2: 134, width: 8, opacity: 0.7 };
const LABEL = { x: 172, y: 164, w: 168, h: 228, r: 14, width: 10 };
const BALL = { cx: 256, cy: 278, r: 62, ring: 12, band: 10, bandIn: 24, knob: 22, dark: 11, darkWidth: 7 };
const BALL_TINY = { cx: 256, cy: 270, r: 74, ring: 12, band: 10, bandIn: 32, knob: 30, dark: 0, darkWidth: 0 };
// Weitester Punkt vom Mittelpunkt (256, 256): spitze Ecke oben links + halbe Linie → für den sicheren Bereich bei Android
const REACH = Math.hypot(144 - 256, 84 - 256) + 8;

const n = v => +v.toFixed(2);
const circle = (cx, cy, r) => `M${n(cx - r)},${n(cy)}A${n(r)},${n(r)} 0 1,1 ${n(cx + r)},${n(cy)}A${n(r)},${n(r)} 0 1,1 ${n(cx - r)},${n(cy)}Z`;
const roundRect = ({ x, y, w, h, r }) =>
  `M${x + r},${y}H${x + w - r}A${r},${r} 0 0,1 ${x + w},${y + r}V${y + h - r}A${r},${r} 0 0,1 ${x + w - r},${y + h}` +
  `H${x + r}A${r},${r} 0 0,1 ${x},${y + h - r}V${y + r}A${r},${r} 0 0,1 ${x + r},${y}Z`;

// Formen des Symbols. bold > 1 macht die Linien für kleine Größen dicker, detail = false lässt die Kontakte weg
// (verschwimmen unter 32 px). mono: einfarbig (Android 13 „Designfarben“) – der dunkle Ring im Knopf wird zum Loch.
// color: 'neon' = Verlauf (SVG-Verweis), sonst eine Farbe.
// tiny: nur Modul + großer Ball (16–24 px – Etikett und Kontakte wären dort nur Matsch)
function shapes({ bold = 1, detail = true, tiny = false, mono = false, color = 'neon' } = {}) {
  const { cx, cy, r, ring, band, bandIn, knob, dark, darkWidth } = tiny ? BALL_TINY : BALL;
  const s = [{ d: CARD, stroke: color, width: 16 * bold }];
  if (detail && !tiny) s.push(...CONTACTS.xs.map(x => ({ d: `M${x} ${CONTACTS.y1}V${CONTACTS.y2}`, stroke: color,
                                                  width: CONTACTS.width * bold, opacity: CONTACTS.opacity })));
  if (!tiny) s.push({ d: roundRect(LABEL), stroke: color, width: LABEL.width * bold });
  s.push({ d: circle(cx, cy, r), stroke: color, width: ring * bold });
  // Band vom Ring bis kurz vor den Knopf (Entwurf: 194–232 und 280–318)
  s.push({ d: `M${cx - r},${cy}H${cx - bandIn}M${cx + bandIn},${cy}H${cx + r}`, stroke: color, width: band * bold });
  if (mono) {
    const holeIn = dark - darkWidth / 2, holeOut = dark + darkWidth / 2;
    s.push({ d: circle(cx, cy, (knob + holeOut) / 2), stroke: color, width: knob - holeOut });
    s.push({ d: circle(cx, cy, holeIn), fill: color });
  } else {
    s.push({ d: circle(cx, cy, knob), fill: color });
    if (dark) s.push({ d: circle(cx, cy, dark), stroke: DARK, width: darkWidth });
  }
  return s;
}

// ---- SVG ----
const stops = list => list.map(([o, c]) => `<stop offset="${o}" stop-color="${c}"/>`).join('');
const paint = c => c === 'neon' ? 'url(#neon)' : c;
const svgShapes = list => list.map(p => p.fill
  ? `<path d="${p.d}" fill="${paint(p.fill)}"/>`
  : `<path d="${p.d}" fill="none" stroke="${paint(p.stroke)}" stroke-width="${n(p.width)}"` +
    `${p.opacity ? ` opacity="${p.opacity}"` : ''}/>`).join('\n    ');
const defs = (bgFrom, bgTo) => `<defs>
  <linearGradient id="bg" gradientUnits="userSpaceOnUse" x1="${bgFrom[0]}" y1="${bgFrom[1]}" x2="${bgTo[0]}" y2="${bgTo[1]}">${stops(BACKGROUND)}</linearGradient>
  <linearGradient id="neon" gradientUnits="userSpaceOnUse" x1="${NEON_LINE.x1}" y1="${NEON_LINE.y1}" x2="${NEON_LINE.x2}" y2="${NEON_LINE.y2}">${stops(NEON)}</linearGradient>
  <filter id="glow" x="-20%" y="-20%" width="140%" height="140%">
    <feGaussianBlur in="SourceGraphic" stdDeviation="${GLOW.blur}" result="b"/>
    <feComponentTransfer in="b" result="b2"><feFuncA type="linear" slope="${GLOW.alpha}"/></feComponentTransfer>
    <feMerge><feMergeNode in="b2"/><feMergeNode in="SourceGraphic"/></feMerge>
  </filter>
</defs>`;
// zoom > 1 vergrößert das Modul um die Mitte (kleine Größen: weniger Rand, mehr Pixel fürs Motiv)
const symbol = opts => `<g transform="translate(256 256) scale(${opts.zoom || 1}) translate(-256 -256)">
  <g filter="url(#glow)" stroke-linecap="round" stroke-linejoin="round">
    ${svgShapes(shapes(opts))}
  </g></g>`;

// Windows/Vorlage: abgerundetes Quadrat (corner = 0 → eckig)
function svgDesktop(corner, opts = {}) {
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512">
<!-- PokéHub Emu – erzeugt von tools/pokehub/gen-icon.mjs, nicht von Hand ändern -->
${defs([0, 0], [512, 512])}
<rect width="512" height="512" rx="${corner}" fill="url(#bg)"/>
${symbol(opts)}
</svg>
`;
}

// Android: adaptives Symbol 108 × 108 dp, sichtbar sind die mittleren 72 dp, garantiert ein Kreis mit r 33 dp.
// Der Entwurf wird so verkleinert, dass die Ecke oben links bei r 33,8 dp liegt (Kreis-Maske Pixel: r 36).
const SCALE = +(33.8 / REACH).toFixed(4);
const SHIFT = n(54 - 256 * SCALE);
// Vordergrund (durchsichtig, 108 × 108) – Verläufe und Leuchten in Entwurfs-Einheiten, daher die innere Gruppe
function svgAndroidForeground() {
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 108 108">
${defs([0, 0], [512, 512])}
<g transform="translate(${SHIFT} ${SHIFT}) scale(${SCALE})">
  ${symbol({})}
</g>
</svg>
`;
}
// Hintergrund-Verlauf liegt über dem sichtbaren Bereich 18…90 dp → in Entwurfs-Einheiten umrechnen
const toDesign = v => n((v - SHIFT) / SCALE);
function svgAndroidRound() {
  // Android 7: rundes PNG = sichtbarer Kreis des adaptiven Symbols
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="18 18 72 72">
<g transform="translate(${SHIFT} ${SHIFT}) scale(${SCALE})">
  ${defs([toDesign(18), toDesign(18)], [toDesign(90), toDesign(90)])}
  <circle cx="256" cy="256" r="${n(36 / SCALE)}" fill="url(#bg)"/>
  ${symbol({})}
</g>
</svg>
`;
}

// ---- Android-Vektoren ----
const argb = c => '#FF' + c.slice(1).toUpperCase();
const vecHead = (aapt) => `<?xml version="1.0" encoding="utf-8"?>
<!-- PokéHub Emu – erzeugt von tools/pokehub/gen-icon.mjs im Desktop-Fork, nicht von Hand ändern -->
<vector xmlns:android="http://schemas.android.com/apk/res/android"${aapt ? '\n    xmlns:aapt="http://schemas.android.com/aapt"' : ''}
    android:width="108dp"
    android:height="108dp"
    android:viewportWidth="108"
    android:viewportHeight="108">
`;
function vecBackground() {
  const items = BACKGROUND.map(([o, c]) => `                <item android:offset="${o}" android:color="${argb(c)}" />`).join('\n');
  return vecHead(true) + `    <path android:pathData="M0,0h108v108h-108z">
        <aapt:attr name="android:fillColor">
            <gradient
                android:type="linear"
                android:startX="18"
                android:startY="18"
                android:endX="90"
                android:endY="90">
${items}
            </gradient>
        </aapt:attr>
    </path>
</vector>
`;
}
function vecMonochrome() {
  const paths = shapes({ mono: true, color: '#ffffff' }).map(p => p.fill
    ? `        <path\n            android:fillColor="${argb(p.fill)}"\n            android:pathData="${p.d}" />`
    : `        <path\n            android:pathData="${p.d}"\n            android:strokeColor="${argb(p.stroke)}"\n` +
      `            android:strokeWidth="${n(p.width)}"\n${p.opacity ? `            android:strokeAlpha="${p.opacity}"\n` : ''}` +
      `            android:strokeLineCap="round"\n            android:strokeLineJoin="round" />`).join('\n');
  return vecHead(false) + `    <group
        android:scaleX="${SCALE}"
        android:scaleY="${SCALE}"
        android:translateX="${SHIFT}"
        android:translateY="${SHIFT}">
${paths}
    </group>
</vector>
`;
}
const ADAPTIVE = `<?xml version="1.0" encoding="utf-8"?>
<!-- PokéHub Emu – App-Symbol (erzeugt von tools/pokehub/gen-icon.mjs im Desktop-Fork) -->
<adaptive-icon xmlns:android="http://schemas.android.com/apk/res/android">
    <background android:drawable="@drawable/pokehub_launcher_background" />
    <foreground android:drawable="@mipmap/pokehub_launcher_foreground" />
    <monochrome android:drawable="@drawable/pokehub_launcher_monochrome" />
</adaptive-icon>
`;

// ---- Hilfen ----
const tmp = mkdtempSync(join(tmpdir(), 'pokehub-icon-'));
function render(svg, size, out) {
  const src = join(tmp, 'icon.svg');
  writeFileSync(src, svg);
  execFileSync(RSVG, ['-w', String(size), '-h', String(size), '-o', out, src]);
}
// .ico mit PNG-Einträgen (Windows Vista und neuer)
function writeIco(pngs, out) {
  const head = Buffer.alloc(6 + 16 * pngs.length);
  head.writeUInt16LE(0, 0); head.writeUInt16LE(1, 2); head.writeUInt16LE(pngs.length, 4);
  let offset = head.length;
  pngs.forEach(({ size, data }, i) => {
    const e = 6 + 16 * i;
    head.writeUInt8(size >= 256 ? 0 : size, e); head.writeUInt8(size >= 256 ? 0 : size, e + 1);
    head.writeUInt16LE(1, e + 4); head.writeUInt16LE(32, e + 6);
    head.writeUInt32LE(data.length, e + 8); head.writeUInt32LE(offset, e + 12);
    offset += data.length;
  });
  writeFileSync(out, Buffer.concat([head, ...pngs.map(p => p.data)]));
}
const write = (file, text) => { mkdirSync(dirname(file), { recursive: true }); writeFileSync(file, text); console.log('  ' + file); };

// Kleine Größen: dickere Linien, ohne Kontakte, bis 24 px nur Modul + Ball
const optsFor = size => size <= 24 ? { bold: 1.7, tiny: true, zoom: 1.15 }
                      : size <= 32 ? { bold: 1.5, detail: false }
                      : size <= 48 ? { bold: 1.3 } : {};
const CORNER = 92;                       // abgerundet wie moderne Windows-Symbole

// ---- Vorschau (nur zum Ansehen, schreibt nichts ins Repo) ----
const pi = process.argv.indexOf('--preview');
if (pi > 0) {
  const dir = resolve(process.argv[pi + 1]);
  mkdirSync(dir, { recursive: true });
  for (const size of [16, 20, 24, 32, 48, 256]) render(svgDesktop(CORNER, optsFor(size)), size, join(dir, `win-${size}.png`));
  render(svgAndroidForeground(), 432, join(dir, 'android-fg.png'));
  render(svgAndroidRound(), 192, join(dir, 'android-round.png'));
  writeFileSync(join(dir, 'desktop.svg'), svgDesktop(CORNER));
  writeFileSync(join(dir, 'android-fg.svg'), svgAndroidForeground());
  writeFileSync(join(dir, 'android-bg.xml'), vecBackground());
  console.log(`Vorschau in ${dir} (Android: Maßstab ${SCALE}, Versatz ${SHIFT}).`);
  rmSync(tmp, { recursive: true, force: true });
  process.exit(0);
}

// ---- Windows ----
const desk = join(ROOT, 'src/nuzlocke/desktop/icons/app');
mkdirSync(desk, { recursive: true });
console.log('Windows:');
write(join(desk, 'pokehub-emu.svg'), svgDesktop(0));
const icoPngs = [16, 20, 24, 32, 40, 48, 64, 128, 256].map(size => {
  const f = join(tmp, `ico-${size}.png`);
  render(svgDesktop(CORNER, optsFor(size)), size, f);
  return { size, data: readFileSync(f) };
});
writeIco(icoPngs, join(desk, 'pokehub-emu.ico'));
console.log('  ' + join(desk, 'pokehub-emu.ico'));
for (const size of [16, 32, 48, 256, 384]) {
  const out = join(desk, `app-${size}.png`);
  render(svgDesktop(CORNER, optsFor(size)), size, out);
  console.log('  ' + out);
}

// ---- Android ----
const ai = process.argv.indexOf('--android');
if (ai > 0) {
  const res = join(resolve(process.argv[ai + 1]), 'app/src/main/res');
  console.log('Android:');
  write(join(res, 'drawable/pokehub_launcher_background.xml'), vecBackground());
  write(join(res, 'drawable/pokehub_launcher_monochrome.xml'), vecMonochrome());
  write(join(res, 'mipmap-anydpi-v26/pokehub_launcher.xml'), ADAPTIVE);
  const oldFg = join(res, 'drawable/pokehub_launcher_foreground.xml');   // bis 11.12. Vektor, jetzt PNG je Dichte
  if (existsSync(oldFg)) { rmSync(oldFg); console.log('  gelöscht: ' + oldFg); }
  for (const [dpi, size] of [['mdpi', 48], ['hdpi', 72], ['xhdpi', 96], ['xxhdpi', 144], ['xxxhdpi', 192]]) {
    const dir = join(res, `mipmap-${dpi}`);
    mkdirSync(dir, { recursive: true });
    render(svgAndroidForeground(), size * 108 / 48, join(dir, 'pokehub_launcher_foreground.png'));
    render(svgAndroidRound(), size, join(dir, 'pokehub_launcher.png'));
    console.log(`  ${dir}/pokehub_launcher{,_foreground}.png`);
  }
  // Startbild: Android 12+ zeigt das Bild ohne Hintergrund auf 288 dp, sichtbar ist ein Kreis von 192 dp – dasselbe
  // Verhältnis wie beim adaptiven Vordergrund (72 von 108), daher dasselbe Bild. Eine Dichte reicht (xxhdpi, 864 px).
  const splash = join(res, 'drawable-xxhdpi/pokehub_splash.png');
  mkdirSync(dirname(splash), { recursive: true });
  render(svgAndroidForeground(), 288 * 3, splash);
  console.log('  ' + splash);
  write(join(res, 'values/pokehub_splash.xml'), `<?xml version="1.0" encoding="utf-8"?>
<!-- PokéHub Emu – erzeugt von tools/pokehub/gen-icon.mjs im Desktop-Fork, nicht von Hand ändern -->
<resources>
    <!-- Startbild: Mitte des Symbol-Hintergrunds -->
    <color name="pokehub_splash_background">${argb(BACKGROUND[1][1])}</color>
</resources>
`);
}
rmSync(tmp, { recursive: true, force: true });
console.log(`Fertig (Android: Maßstab ${SCALE}, Versatz ${SHIFT}).`);
