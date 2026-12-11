// PokéHub Emu – App-Symbol erzeugen (Nico, 11.12.2026: Entwurf „4d“).
// Emulator-Fenster mit Hub-Ball (Maße wie Hub icons/icon-512.png), senkrechter Verlauf in den Farben des GTA-VI-Logos,
// alles flach weiß. Eine Quelle für alles:
//   Windows: src/nuzlocke/desktop/icons/app/ → pokehub-emu.svg (Vorlage), pokehub-emu.ico (in der .exe),
//            app-16/32/48/256.png (Fenster-Symbol über qrc)
//   Android (mit --android <Pfad zum Android-Fork>): adaptives Symbol (Hintergrund, Vordergrund, einfarbig) als
//            Vektor + runde PNGs für Android 7 (mipmap-*/pokehub_launcher.png)
// Aufruf (aus dem Desktop-Fork): node tools/pokehub/gen-icon.mjs [--android ../melonDS-android]
// Braucht rsvg-convert aus MSYS2 (C:\msys64\ucrt64\bin).

import { execFileSync } from 'node:child_process';
import { mkdirSync, writeFileSync, readFileSync, rmSync, mkdtempSync } from 'node:fs';
import { join, dirname, resolve } from 'node:path';
import { tmpdir } from 'node:os';
import { fileURLToPath } from 'node:url';

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), '../..');
const RSVG = process.platform === 'win32' ? 'C:\\msys64\\ucrt64\\bin\\rsvg-convert.exe' : 'rsvg-convert';

// ---- Entwurf (Einheiten: 512 × 512) ----
const GRADIENT = [[0, '#2f5ed6'], [0.22, '#6a57d2'], [0.42, '#b543c2'], [0.55, '#ea4cb4'], [0.66, '#ff5f9c'],
                  [0.8, '#fb7480'], [1, '#e8834f']];
const WHITE = '#f6f1ff', DARK = '#1e023f';
const FRAME = { x: 66, y: 86, w: 380, h: 340, r: 30, width: 16 };
const TITLE = { y: 150, x1: 74, x2: 438, width: 11 };
const DOTS = { y: 118, xs: [112, 144, 176], r: 11 };
// Ball: Hub-Logo r 165 → hier r 104 (Ring 22, Band 18, Scheibe 66, dunkler Ring r 37 / 15)
const K = 104 / 165;
const BALL = { cx: 256, cy: 290, r: 104, ring: 22 * K, band: 18 * K, disc: 66 * K, dark: 37 * K, darkWidth: 15 * K };
// Weitester Punkt vom Mittelpunkt (256, 256): Fensterecke außen → für den sicheren Bereich bei Android
const REACH = Math.hypot(FRAME.x + FRAME.w + FRAME.width / 2 - (FRAME.r + FRAME.width / 2) - 256,
                         FRAME.y - FRAME.width / 2 + (FRAME.r + FRAME.width / 2) - 256) + FRAME.r + FRAME.width / 2;

const n = v => +v.toFixed(2);
const circle = (cx, cy, r) => `M${n(cx - r)},${n(cy)}A${n(r)},${n(r)} 0 1,1 ${n(cx + r)},${n(cy)}A${n(r)},${n(r)} 0 1,1 ${n(cx - r)},${n(cy)}Z`;
const roundRect = ({ x, y, w, h, r }) =>
  `M${x + r},${y}H${x + w - r}A${r},${r} 0 0,1 ${x + w},${y + r}V${y + h - r}A${r},${r} 0 0,1 ${x + w - r},${y + h}` +
  `H${x + r}A${r},${r} 0 0,1 ${x},${y + h - r}V${y + r}A${r},${r} 0 0,1 ${x + r},${y}Z`;
const bandPath = () => {
  const { cx, cy, r, disc } = BALL;
  return `M${n(cx - r)},${cy}H${n(cx - disc)}M${n(cx + disc)},${cy}H${n(cx + r)}`;
};

// Formen des Symbols; bold > 1 macht die Linien für 16–32 px dicker (sonst verschwimmen sie)
// mono: einfarbig (Android 13 „Designfarben“) – der dunkle Ring wird zum Loch
function shapes(bold = 1, mono = false) {
  const { cx, cy, r, ring, band, disc, dark, darkWidth } = BALL;
  const s = [
    { d: roundRect(FRAME), stroke: WHITE, width: FRAME.width * bold, cap: 'round' },
    { d: `M${TITLE.x1},${TITLE.y}H${TITLE.x2}`, stroke: WHITE, width: TITLE.width * bold, cap: 'round' },
    ...DOTS.xs.map(x => ({ d: circle(x, DOTS.y, DOTS.r), fill: WHITE })),
    { d: circle(cx, cy, r), stroke: WHITE, width: ring * bold },
    { d: bandPath(), stroke: WHITE, width: band * bold, cap: 'butt' },
  ];
  const inner = dark - darkWidth / 2, outer = dark + darkWidth / 2;
  if (mono) {
    s.push({ d: circle(cx, cy, (outer + disc) / 2), stroke: WHITE, width: disc - outer });
    s.push({ d: circle(cx, cy, inner), fill: WHITE });
  } else {
    s.push({ d: circle(cx, cy, disc), fill: WHITE });
    s.push({ d: circle(cx, cy, dark), stroke: DARK, width: darkWidth });
  }
  return s;
}

// ---- SVG ----
const svgStops = () => GRADIENT.map(([o, c]) => `<stop offset="${o}" stop-color="${c}"/>`).join('');
const svgShapes = (list) => list.map(p => p.fill
  ? `<path d="${p.d}" fill="${p.fill}"/>`
  : `<path d="${p.d}" fill="none" stroke="${p.stroke}" stroke-width="${n(p.width)}" stroke-linecap="${p.cap || 'butt'}" stroke-linejoin="round"/>`).join('\n  ');

// Windows/Vorlage: abgerundetes Quadrat (corner = 0 → eckig wie der Hub)
function svgDesktop(corner, bold = 1) {
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512">
  <!-- PokéHub Emu – erzeugt von tools/pokehub/gen-icon.mjs, nicht von Hand ändern -->
  <defs><linearGradient id="g" gradientUnits="userSpaceOnUse" x1="0" y1="0" x2="0" y2="512">${svgStops()}</linearGradient></defs>
  <rect width="512" height="512" rx="${corner}" fill="url(#g)"/>
  ${svgShapes(shapes(bold))}
</svg>
`;
}

// Android: adaptives Symbol 108 × 108 dp, sichtbar sind die mittleren 72 dp, garantiert ein Kreis mit r 33 dp.
// Der Entwurf wird so verkleinert, dass die Fensterecke bei r 33,8 dp liegt (Kreis-Maske Pixel: r 36).
const SCALE = +(33.8 / REACH).toFixed(4);
const SHIFT = n(54 - 256 * SCALE);
function svgAndroidRound() {
  // Android 7: rundes PNG = sichtbarer Kreis des adaptiven Symbols
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="18 18 72 72">
  <defs><linearGradient id="g" gradientUnits="userSpaceOnUse" x1="0" y1="18" x2="0" y2="90">${svgStops()}</linearGradient></defs>
  <circle cx="54" cy="54" r="36" fill="url(#g)"/>
  <g transform="translate(${SHIFT} ${SHIFT}) scale(${SCALE})">
  ${svgShapes(shapes())}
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
  const items = GRADIENT.map(([o, c]) => `                <item android:offset="${o}" android:color="${argb(c)}" />`).join('\n');
  return vecHead(true) + `    <path android:pathData="M0,0h108v108h-108z">
        <aapt:attr name="android:fillColor">
            <gradient
                android:type="linear"
                android:startX="54"
                android:startY="18"
                android:endX="54"
                android:endY="90">
${items}
            </gradient>
        </aapt:attr>
    </path>
</vector>
`;
}
function vecShapes(mono) {
  const paths = shapes(1, mono).map(p => p.fill
    ? `        <path\n            android:fillColor="${argb(p.fill)}"\n            android:pathData="${p.d}" />`
    : `        <path\n            android:pathData="${p.d}"\n            android:strokeColor="${argb(p.stroke)}"\n            android:strokeWidth="${n(p.width)}"\n            android:strokeLineCap="${p.cap || 'butt'}"\n            android:strokeLineJoin="round" />`).join('\n');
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
    <foreground android:drawable="@drawable/pokehub_launcher_foreground" />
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

// ---- Windows ----
const desk = join(ROOT, 'src/nuzlocke/desktop/icons/app');
mkdirSync(desk, { recursive: true });
console.log('Windows:');
write(join(desk, 'pokehub-emu.svg'), svgDesktop(0));
const CORNER = 92;                       // abgerundet wie moderne Windows-Symbole
const boldFor = size => size <= 24 ? 1.7 : size <= 48 ? 1.35 : 1;
const icoPngs = [16, 20, 24, 32, 40, 48, 64, 128, 256].map(size => {
  const f = join(tmp, `ico-${size}.png`);
  render(svgDesktop(CORNER, boldFor(size)), size, f);
  return { size, data: readFileSync(f) };
});
writeIco(icoPngs, join(desk, 'pokehub-emu.ico'));
console.log('  ' + join(desk, 'pokehub-emu.ico'));
// 16–256: Fenster-Symbol · 384: Startbild im Spielfenster statt der Melone (Screen.cpp, „File->Open ROM…“)
for (const size of [16, 32, 48, 256, 384]) {
  const out = join(desk, `app-${size}.png`);
  render(svgDesktop(CORNER, boldFor(size)), size, out);
  console.log('  ' + out);
}

// ---- Android ----
const ai = process.argv.indexOf('--android');
if (ai > 0) {
  const res = join(resolve(process.argv[ai + 1]), 'app/src/main/res');
  console.log('Android:');
  write(join(res, 'drawable/pokehub_launcher_background.xml'), vecBackground());
  write(join(res, 'drawable/pokehub_launcher_foreground.xml'), vecShapes(false));
  write(join(res, 'drawable/pokehub_launcher_monochrome.xml'), vecShapes(true));
  write(join(res, 'mipmap-anydpi-v26/pokehub_launcher.xml'), ADAPTIVE);
  for (const [dpi, size] of [['mdpi', 48], ['hdpi', 72], ['xhdpi', 96], ['xxhdpi', 144], ['xxxhdpi', 192]]) {
    const out = join(res, `mipmap-${dpi}/pokehub_launcher.png`);
    mkdirSync(dirname(out), { recursive: true });
    render(svgAndroidRound(), size, out);
    console.log('  ' + out);
  }
}
rmSync(tmp, { recursive: true, force: true });
console.log(`Fertig (Android: Maßstab ${SCALE}, Versatz ${SHIFT}).`);
