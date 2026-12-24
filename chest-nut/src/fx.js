// Post processing, the Post tab of the dev panel. Layers over the whole game, text and items too,
// but under the panel itself; none of them exist for the mouse. A layer whose sliders are all at rest is not drawn at all.
const FX_KEY = 'chestnut.fx';
// Dithering. A pattern is a square tile that says how bright a spot has to be before it gets the next color:
// size, then a function of x and y. Only the order of the values counts, fxRanks() spreads them evenly.
const fxTri = (v, n) => { const m = ((v % n) + n) % n; return Math.abs(m - n / 2 + 0.25); };      // up and down, once every n
const fxCos = (v, n) => Math.cos((v + 0.5) / n * Math.PI * 2);
const FX_DITHERS = [
  ['Bayer 2x2', 2, (x, y) => fxBayer(x, y, 1)], ['Bayer 4x4', 4, (x, y) => fxBayer(x, y, 2)], ['Bayer 8x8', 8, (x, y) => fxBayer(x, y, 3)],
  ['Blue noise', 64, null], ['White noise', 128, () => Math.random()],
  ['Dots', 6, (x, y) => -fxCos(x, 6) - fxCos(y, 6)], ['Dots, slanted', 8, (x, y) => -fxCos(x, 8) * fxCos(y, 8)],
  ['Lines', 4, (x, y) => fxTri(y, 4)], ['Upright lines', 4, x => fxTri(x, 4)], ['Slanted lines', 6, (x, y) => fxTri(x + y, 6)],
  ['Crosshatch', 8, (x, y) => Math.min(fxTri(x + y, 8), fxTri(x - y, 8) + 0.6)], ['Weave', 8, (x, y) => (x >> 2) + (y >> 2) & 1 ? fxTri(x, 4) : fxTri(y, 4)],
];
// Color sets, dark to light: the picture goes gray and every brightness gets its color. The first keeps the colors as they are.
const FX_SETS = [
  ['Real colors'], ['Black and white', '#000000', '#ffffff'], ['Four grays', '#000000', '#555555', '#aaaaaa', '#ffffff'], ['Ink on paper', '#161314', '#cbad91'],
  ['Handheld', '#0c2e0e', '#2b561d', '#69804a', '#bdb460'], ['Green terminal', '#010b12', '#164619', '#4e8f55', '#adc165'], ['Amber terminal', '#000000', '#6f4b2b', '#c27638', '#dcd483'],
  ['CGA', '#000000', '#ae3875', '#659bb1', '#ffffff'], ['Blood', '#000000', '#5b2c2d', '#bc4042', '#dcd483'], ['Bone', '#161314', '#5a402f', '#a8996b', '#edf5f4'],
  ['Ice', '#010b12', '#26335e', '#5279af', '#91b3c0', '#edf5f4'], ['Torchlight', '#000000', '#231f42', '#61234a', '#8c3638', '#c27638', '#d3b56a', '#dcd483', '#ffffff'],
];
// key, name, at rest, min, max, step, unit (or a list of names to pick from)
const FX_LIST = [
  ['World only'],                                      // the ground with its crates and rocks, under the loot and the chests; see gradeWorld() in game.js
  ['wbright', 'Brightness', 1, 0, 1.8, 0.02, '%'], ['wcontrast', 'Contrast', 1, 0.4, 2, 0.02, '%'], ['wgamma', 'Gamma', 1, 0.4, 2, 0.02, ''],
  ['wsat', 'Saturation', 1, 0, 2.5, 0.05, '%'], ['whue', 'Hue', 0, -180, 180, 2, '°'], ['wtint', 'Tint', 0, 0, 0.8, 0.02, '%'], ['wtintc', 'Tint color', 2, 0, 127, 1, 'color'],
  ['wvig', 'Dark edges', 0, 0, 1, 0.02, '%'], ['wvigsize', 'Edges from', 0.3, 0, 0.95, 0.02, '%'],
  ['Color'],
  ['bright', 'Brightness', 1, 0.4, 1.8, 0.02, '%'], ['contrast', 'Contrast', 1, 0.4, 2, 0.02, '%'], ['gamma', 'Gamma', 1, 0.5, 2, 0.02, ''],
  ['sat', 'Saturation', 1, 0, 2.5, 0.05, '%'], ['hue', 'Hue', 0, -180, 180, 2, '°'], ['sepia', 'Sepia', 0, 0, 1, 0.02, '%'],
  ['tint', 'Tint', 0, 0, 0.8, 0.02, '%'], ['tintc', 'Tint color', 2, 0, 127, 1, 'color'],
  ['Lens'],
  ['bloom', 'Bloom', 0, 0, 2, 0.05, '%'], ['bloomcut', 'Bloom from', 0.5, 0, 0.9, 0.02, '%'], ['bloomsize', 'Bloom size', 8, 1, 30, 1, 'px'],
  ['chroma', 'Color split', 0, 0, 8, 0.5, 'px'], ['sharp', 'Sharpen', 0, 0, 1.5, 0.05, '%'], ['blur', 'Blur', 0, 0, 5, 0.1, 'px'],
  ['vig', 'Vignette', 0, 0, 1, 0.02, '%'], ['vigsize', 'Vignette from', 0.5, 0, 0.95, 0.02, '%'],
  ['Dither'],
  ['dither', 'Dither', 0, 0, 1.5, 0.02, '%'], ['dpat', 'Pattern', 1, 0, FX_DITHERS.length - 1, 1, FX_DITHERS.map(d => d[0])], ['dsize', 'Dot size', 1, 1, 8, 1, 'px'],
  ['levels', 'Color steps', 0, 0, 16, 1, 'steps'], ['dset', 'Color set', 0, 0, FX_SETS.length - 1, 1, FX_SETS.map(s => s[0])],
  ['dbias', 'Lighter', 0, -0.5, 0.5, 0.01, '%'], ['dsplit', 'Split colors', 0, 0, 1, 1, ['Off', 'On']], ['dmove', 'Shimmer', 0, 0, 12, 1, '/s'],
  ['Old hardware'],
  ['scan', 'Scanlines', 0, 0, 1, 0.02, '%'], ['scansize', 'Line height', 3, 2, 8, 1, 'px'], ['mask', 'Phosphor mask', 0, 0, 1, 0.02, '%'],
  ['tube', 'Tube corners', 0, 0, 120, 2, 'px'], ['roll', 'Rolling bar', 0, 0, 1, 0.02, '%'],
  ['Moving'],
  ['grain', 'Grain', 0, 0, 1, 0.02, '%'], ['grainsize', 'Grain size', 1, 1, 5, 1, 'px'], ['torch', 'Torch flicker', 0, 0, 1, 0.02, '%'],
];
const FX_SET = FX_LIST.filter(f => f.length > 1), FX_REST = Object.fromEntries(FX_SET.map(f => [f[0], f[2]]));
const FX_PRESETS = {
  Default: { contrast: 1.2, bloomcut: 0, bloomsize: 1, vigsize: 0, dither: 0.5, dpat: 0, dmove: 1, scan: 0.1, scansize: 2 },      // what the game starts with, goochie's pick
  Off: {},
  Dungeon: { bright: 0.94, contrast: 1.16, sat: 0.85, tint: 0.1, tintc: 9, bloom: 0.5, bloomcut: 0.5, bloomsize: 12, vig: 0.75, vigsize: 0.42, grain: 0.16, torch: 0.5 },
  'CRT monitor': { bright: 1.18, contrast: 1.08, sat: 1.15, bloom: 0.5, bloomcut: 0.4, bloomsize: 5, chroma: 0.5, vig: 0.45, vigsize: 0.55, scan: 0.34, scansize: 3, mask: 0.3, tube: 36, roll: 0.12 },
  'VHS rental': { bright: 1.05, contrast: 0.92, sat: 1.3, hue: -6, bloom: 0.4, bloomcut: 0.45, bloomsize: 8, chroma: 1.5, blur: 0.3, scan: 0.14, scansize: 4, grain: 0.2, grainsize: 2, vig: 0.3, roll: 0.4 },
  'Silent film': { contrast: 1.25, sat: 0, sepia: 0.4, bloom: 0.35, bloomcut: 0.5, bloomsize: 10, vig: 0.85, vigsize: 0.4, grain: 0.42, grainsize: 2, torch: 0.6 },
  'Bad video card': { contrast: 1.1, sat: 1.25, levels: 5, dither: 0.8, scan: 0.12, scansize: 2 },
  '1-bit': { contrast: 1.15, gamma: 1.5, sharp: 0.4, dither: 0.7, dpat: 3, dset: 1 },
  Handheld: { contrast: 1.1, gamma: 1.6, dither: 0.8, dpat: 1, dsize: 2, dset: 4 },
  Newspaper: { contrast: 1.15, gamma: 1.5, sharp: 0.4, dither: 0.6, dpat: 5, dset: 3 },
  'Amber screen': { gamma: 1.4, bloom: 0.3, dither: 0.8, dpat: 7, dset: 6, vig: 0.4, tube: 30 },
  CGA: { gamma: 1.5, dither: 1, dpat: 2, dset: 7 },
  'Blood etching': { contrast: 1.1, gamma: 1.5, sharp: 0.4, dither: 1, dpat: 10, dset: 8, vig: 0.4 },
};
// The world has presets of its own, and the ones above leave it alone.
const FX_WORLDS = {
  'As is': {},
  Darker: { wbright: 0.66, wsat: 0.9, wvig: 0.4, wvigsize: 0.3 },
  Night: { wbright: 0.66, wsat: 0.35, whue: -140, wvig: 0.6, wvigsize: 0.25 },
  'Pitch black': { wbright: 0.5, wsat: 0.8, wvig: 1, wvigsize: 0.1 },
};
const FX_WKEYS = FX_SET.map(f => f[0]).filter(k => k[0] === 'w'), FX_WREST = Object.fromEntries(FX_WKEYS.map(k => [k, FX_REST[k]]));
let fxWorldChanged = () => {};                         // game.js puts its gradeWorld here
// What the world sliders make of one color, 0 to 255 in and out.
function fxWorldColor(c) {
  c = c.map(v => (Math.min(1, Math.max(0, v / 255 * FX.wbright)) ** (1 / FX.wgamma) - 0.5) * FX.wcontrast + 0.5);
  if (FX.whue) {                                       // turned around the gray axis
    const a = FX.whue * Math.PI / 180, cos = Math.cos(a), p = (1 - cos) / 3, q = Math.sin(a) / Math.sqrt(3), [r, g, b] = c;
    c = [r * (cos + p) + g * (p - q) + b * (p + q), r * (p + q) + g * (cos + p) + b * (p - q), r * (p - q) + g * (p + q) + b * (cos + p)];
  }
  const gray = 0.3 * c[0] + 0.59 * c[1] + 0.11 * c[2], t = parseInt(PALETTE[FX.wtintc].slice(1), 16);
  return c.map((v, i) => Math.min(255, Math.max(0, ((gray + (v - gray) * FX.wsat) * 255) * (1 - FX.wtint) + (t >> (16 - i * 8) & 255) * FX.wtint)));
}
const FX_START = { ...FX_REST, ...FX_PRESETS.Default, ...FX_WORLDS.Darker }, FX = { ...FX_START, on: 1, dark: 1 };      // dark: saved since the world starts out darker
function fxTake(o) { for (const [k, , , lo, hi] of FX_SET) if (Number.isFinite(o[k])) FX[k] = Math.min(hi, Math.max(lo, o[k])); }
try { const o = JSON.parse(localStorage.getItem(FX_KEY)); if (o) { fxTake(o); if (o.on === 0) FX.on = 0; if (!o.dark && FX_WKEYS.every(k => FX[k] === FX_REST[k])) Object.assign(FX, FX_WORLDS.Darker); } } catch {}      // older saves that never touched the world get it too
const saveFx = () => { try { localStorage.setItem(FX_KEY, JSON.stringify(FX)); } catch {} };

// bottom to top
const fxLayer = {};
for (const n of ['color', 'lens', 'dither', 'steps', 'tint', 'mask', 'scan', 'roll', 'grain', 'torch', 'vig', 'tube']) {
  const d = fxLayer[n] = document.createElement('div');
  d.className = 'fx'; d.id = 'fx-' + n; d.hidden = true; d.setAttribute('aria-hidden', 'true');
  document.body.append(d);
}
const fxSvg = document.createElement('div');
fxSvg.innerHTML = `<svg width="0" height="0" style="position:absolute" aria-hidden="true">${'<filter x="0" y="0" width="100%" height="100%" color-interpolation-filters="sRGB"></filter>'.repeat(2)}</svg>`;
document.body.append(fxSvg);
let fxNames = 0;
function fxFilter(layer, which, s) {
  const f = fxSvg.querySelectorAll('filter')[which];
  if (f.dataset.s === s) return;
  f.innerHTML = s; f.dataset.s = s; f.id = 'fxf' + ++fxNames;     // a new name each time, or the browser keeps the old look
  fxLayer[layer].style.backdropFilter = `url(#${f.id})`;
}

// black and white dots whose strength is in the alpha, so they lighten and darken evenly
function fxDots(n, f) {
  const c = document.createElement('canvas'), g = c.getContext('2d'); c.width = c.height = n;
  const im = g.createImageData(n, n);
  for (let i = 0; i < n * n; i++) { const v = f(i % n, Math.floor(i / n)); im.data.fill(v > 0 ? 255 : 0, i * 4, i * 4 + 3); im.data[i * 4 + 3] = Math.abs(v) * 255; }
  g.putImageData(im, 0, 0);
  return `url(${c.toDataURL()})`;
}
let fxDrawn = false;
function fxBayer(x, y, bits) { let v = 0; for (let i = 0; i < bits; i++) { const a = x >> i & 1, b = y >> i & 1; v = v * 4 + (a ^ b) * 2 + b; } return v; }
// Every spot goes where the ones before it are furthest away, so the dots never clump and never line up.
function fxBlue(n) {
  const near = new Float32Array(n * n).map(() => Math.random() * 1e-3), out = new Float32Array(n * n), R = 7, w = [];
  for (let y = -R; y <= R; y++) for (let x = -R; x <= R; x++) w.push([x, y, Math.exp(-(x * x + y * y) / 4.5)]);
  for (let k = 0; k < n * n; k++) {
    let at = 0; for (let i = 1; i < n * n; i++) if (near[i] < near[at]) at = i;
    out[at] = k; const ax = at % n, ay = (at - ax) / n;
    for (const [x, y, v] of w) near[(ay + y + n) % n * n + (ax + x + n) % n] += v;
    near[at] = 1e9;
  }
  return out;
}
const fxRanked = [];
function fxRanks(p) {                                  // the tile as numbers from 0 to 1, each equally common; ties go by a fine Bayer order
  if (fxRanked[p]) return fxRanked[p];
  const [, n, f] = FX_DITHERS[p], v = f ? Array.from({ length: n * n }, (_, i) => f(i % n, Math.floor(i / n))) : fxBlue(n), out = new Float32Array(n * n);
  Array.from(v.keys()).sort((a, b) => Math.round((v[a] - v[b]) * 1e4) || fxBayer(a % n, Math.floor(a / n), 3) - fxBayer(b % n, Math.floor(b / n), 3)).forEach((i, k) => { out[i] = (k + 0.5) / (n * n); });
  return fxRanked[p] = out;
}
const fxTiles = {};
function fxTile(p, split) {                            // split: red, green and blue each get their own shift
  if (fxTiles[p + '/' + split]) return fxTiles[p + '/' + split];
  const n = FX_DITHERS[p][1], v = fxRanks(p), c = document.createElement('canvas'), g = c.getContext('2d'), im = g.createImageData(c.width = n, c.height = n), off = split ? Math.max(1, Math.floor(n / 3)) : 0;
  for (let i = 0; i < n * n; i++) { const x = i % n, y = Math.floor(i / n); for (let k = 0; k < 3; k++) im.data[i * 4 + k] = v[(y + (k === 2 ? off : 0)) % n * n + (x + (k === 1 ? off : 0)) % n] * 255; im.data[i * 4 + 3] = 255; }
  g.putImageData(im, 0, 0);
  return fxTiles[p + '/' + split] = `url(${c.toDataURL()})`;
}

function fxChain() {                                   // strings filter steps together
  let s = '', at = 'SourceGraphic', n = 0;
  return { add: (tag, more = '', inner = '') => { const to = 'r' + n++; s += `<${tag} in="${at}" result="${to}" ${more}>${inner}</${tag}>`; return at = to; }, from: a => { at = a; }, at: () => at, done: () => s };
}
const fxEach = a => ['R', 'G', 'B'].map(c => `<feFunc${c} ${a}/>`).join('');
// How far the pattern pushes the picture up and down. At 100% that is exactly one color step.
const fxPush = () => { const set = FX_SETS[FX.dset].length - 1, n = set || FX.levels; return FX.dither * (n >= 2 ? 1 / n : 0.15); };
function fxSteps() {
  const { add, done } = fxChain(), a = fxPush(), set = FX_SETS[FX.dset].slice(1);
  // the tile lies half see-through over the picture, this takes its gray out again so that only the push is left
  if (a || FX.dbias) add('feComponentTransfer', '', fxEach(`type="linear" slope="${1 + a}" intercept="${FX.dbias - a / 2}"`));
  if (set.length) {
    add('feColorMatrix', `type="matrix" values="${'0.3 0.59 0.11 0 0 '.repeat(3)}0 0 0 1 0"`);
    add('feComponentTransfer', '', ['R', 'G', 'B'].map((c, k) => `<feFunc${c} type="discrete" tableValues="${set.map(h => (parseInt(h.slice(1 + k * 2, 3 + k * 2), 16) / 255).toFixed(4)).join(' ')}"/>`).join(''));
  } else if (FX.levels >= 2) add('feComponentTransfer', '', fxEach(`type="discrete" tableValues="${Array.from({ length: FX.levels }, (_, i) => i / (FX.levels - 1)).join(' ')}"`));
  return done();
}

function fxLens() {
  const { add, from, at: now, done } = fxChain(), each = fxEach;
  if (FX.gamma !== 1) add('feComponentTransfer', '', each(`type="gamma" exponent="${1 / FX.gamma}"`));
  if (FX.blur) add('feGaussianBlur', `stdDeviation="${FX.blur}" edgeMode="duplicate"`);
  if (FX.sharp) { const k = FX.sharp; add('feConvolveMatrix', `order="3" preserveAlpha="true" edgeMode="duplicate" divisor="1" kernelMatrix="0 ${-k} 0 ${-k} ${1 + 4 * k} ${-k} 0 ${-k} 0"`); }
  if (FX.chroma) {
    const base = now(), only = i => { from(base); return add('feColorMatrix', `type="matrix" values="${[0, 1, 2].map(r => [0, 1, 2, 3, 4].map(c => +(r === i && c === i)).join(' ')).join(' ')} 0 0 0 1 0"`); };
    only(0); const r = add('feOffset', `dx="${-FX.chroma}"`); const g = only(1); only(2); add('feOffset', `dx="${FX.chroma}"`);
    add('feBlend', `mode="screen" in2="${g}"`); add('feBlend', `mode="screen" in2="${r}"`);
  }
  if (FX.bloom) {
    const base = now(), t = FX.bloomcut, b = FX.bloom;
    add('feComponentTransfer', '', each(`type="linear" slope="${1 / (1 - t)}" intercept="${-t / (1 - t)}"`));
    add('feGaussianBlur', `stdDeviation="${FX.bloomsize}" edgeMode="duplicate"`);
    add('feColorMatrix', `type="matrix" values="${b} 0 0 0 0 0 ${b} 0 0 0 0 0 ${b} 0 0 0 0 0 1 0"`);
    add('feBlend', `mode="screen" in2="${base}"`);
  }
  return done();
}
function applyFx() {
  const L = fxLayer, show = (n, v) => { L[n].hidden = !(FX.on && v); return !L[n].hidden; }, tidy = v => +v.toFixed(3);
  if (!fxDrawn && FX.on && FX.grain) { fxDrawn = true; L.grain.style.backgroundImage = fxDots(256, () => Math.random() * 2 - 1); }
  // dither goes in right before the color steps, that is what makes it a dither
  if (show('dither', FX.dither)) {
    const a = fxPush(), s = L.dither.style;
    s.backgroundImage = fxTile(FX.dpat, FX.dsplit); s.backgroundSize = FX_DITHERS[FX.dpat][1] * FX.dsize + 'px'; s.opacity = (a / (1 + a)).toFixed(4);
    if (!FX.dmove) s.backgroundPosition = '0 0';
  }
  const steps = fxSteps(); if (show('steps', steps)) fxFilter('steps', 1, steps);
  const c = [];
  if (FX.bright !== 1) c.push(`brightness(${FX.bright})`);
  if (FX.contrast !== 1) c.push(`contrast(${FX.contrast})`);
  if (FX.sat !== 1) c.push(`saturate(${FX.sat})`);
  if (FX.hue) c.push(`hue-rotate(${FX.hue}deg)`);
  if (FX.sepia) c.push(`sepia(${FX.sepia})`);
  if (show('color', c.length)) L.color.style.backdropFilter = c.join(' ');
  devEl.style.setProperty('--look', FX.on && c.length ? c.join(' ') : 'none');      // the pictures in the panel, so they look like the ones in the game
  const lens = fxLens();
  if (show('lens', lens)) fxFilter('lens', 0, lens);
  show('tint', FX.tint); L.tint.style.opacity = FX.tint; L.tint.style.background = PALETTE[FX.tintc];
  show('mask', FX.mask); L.mask.style.opacity = FX.mask;
  show('scan', FX.scan); L.scan.style.opacity = FX.scan; L.scan.style.setProperty('--h', FX.scansize + 'px');
  show('roll', FX.roll); L.roll.style.opacity = tidy(FX.roll * 0.5);
  show('grain', FX.grain); L.grain.style.opacity = tidy(FX.grain * 0.5); L.grain.style.backgroundSize = 256 * FX.grainsize + 'px';
  show('torch', FX.torch); L.torch.style.opacity = tidy(FX.torch * 0.15);
  show('vig', FX.vig); L.vig.style.opacity = FX.vig; L.vig.style.setProperty('--from', FX.vigsize * 100 + '%');
  show('tube', FX.tube); L.tube.style.setProperty('--r', FX.tube + 'px');
  fxWorldChanged(); fxTick();
}
// grain jumps about, the torch breathes; the clock only runs while one of them is on
const fxStill = matchMedia('(prefers-reduced-motion: reduce)').matches;
let fxClock = 0, fxMoved = 0;
function fxTick() {
  const want = FX.on && !fxStill && (FX.grain || FX.torch || (FX.dither && FX.dmove));
  if (!want) { clearInterval(fxClock); fxClock = 0; return; }
  if (!fxClock) fxClock = setInterval(fxTick, 80);
  if (document.hidden) return;
  if (FX.dither && FX.dmove && performance.now() - fxMoved > 990 / FX.dmove) {
    fxMoved = performance.now(); const r = () => Math.floor(Math.random() * FX_DITHERS[FX.dpat][1]) * FX.dsize + 'px';
    fxLayer.dither.style.backgroundPosition = r() + ' ' + r();
  }
  if (FX.grain) fxLayer.grain.style.backgroundPosition = `${Math.floor(Math.random() * 256)}px ${Math.floor(Math.random() * 256)}px`;
  if (FX.torch) { const t = performance.now() / 1000; fxLayer.torch.style.opacity = (FX.torch * (0.16 + 0.07 * Math.sin(t * 2.1) + 0.05 * Math.sin(t * 5.3 + 1) + 0.03 * Math.sin(t * 9.7))).toFixed(3); }
}

// ---- the tab
const fxPage = devEl.querySelector('[data-page=post]');
fxPage.innerHTML = `<div class="caps wrap">${Object.keys(FX_PRESETS).map(p => `<button data-fxp="${p}">${p}</button>`).join('')}</div>
  <div class="list">${FX_LIST.map(f => f.length === 1 ? `<h4>${f[0]}</h4>` + (f[0] === 'World only' ? `<div class="caps">${Object.keys(FX_WORLDS).map(p => `<button data-fxw="${p}">${p}</button>`).join('')}</div>` : '') : Array.isArray(f[6]) ? `<label class="pick">${f[1]} <select data-fx="${f[0]}">${f[6].map((n, i) => `<option value="${i}">${n}</option>`).join('')}</select></label>` : `<label>${f[1]} <input type="range" min="${f[3]}" max="${f[4]}" step="${f[5]}" data-fx="${f[0]}"><output></output></label>`).join('')}</div>
  <div class="caps"><button data-fxon></button><button data-fxcopy>Copy settings</button></div>
  <p>Right click a setting to put it back to the default.</p>`;
function drawFx() {
  for (const [k, , , , , , unit] of FX_SET) {
    const i = fxPage.querySelector(`[data-fx=${k}]`), o = i.nextElementSibling, v = FX[k];
    i.value = v;
    if (!o) continue;                                  // a list shows its own pick
    if (k === 'levels') i.disabled = FX.dset > 0;      // a color set brings its own steps
    o.textContent = unit === '%' ? Math.round(v * 100) + '%' : unit === 'color' ? '' : unit === 'steps' ? (v < 2 ? 'off' : v) : v + unit;
    if (unit === 'color') o.style.background = PALETTE[v];
  }
  for (const b of fxPage.querySelectorAll('[data-fxp]')) { const p = { ...FX_REST, ...FX_PRESETS[b.dataset.fxp] }; b.setAttribute('aria-pressed', FX_SET.every(([k]) => FX_WKEYS.includes(k) || FX[k] === p[k])); }
  for (const b of fxPage.querySelectorAll('[data-fxw]')) { const p = { ...FX_WREST, ...FX_WORLDS[b.dataset.fxw] }; b.setAttribute('aria-pressed', FX_WKEYS.every(k => FX[k] === p[k])); }
  fxPage.querySelector('[data-fxon]').textContent = FX.on ? 'Turn off to compare' : 'Turn back on';
}
const fxChanged = () => { applyFx(); saveFx(); drawFx(); };
function fxPreset(name) { const world = Object.fromEntries(FX_WKEYS.map(k => [k, FX[k]])); Object.assign(FX, FX_REST, world, FX_PRESETS[name], { on: 1 }); fxChanged(); }
function fxWorld(name) { Object.assign(FX, FX_WREST, FX_WORLDS[name], { on: 1 }); fxChanged(); }
fxPage.addEventListener('input', e => { FX[e.target.dataset.fx] = +e.target.value; FX.on = 1; fxChanged(); });
for (const how of ['dblclick', 'contextmenu']) fxPage.addEventListener(how, e => {      // right click anywhere on the line, its name and number too
  const i = how === 'dblclick' ? e.target : e.target.closest('label')?.querySelector('[data-fx]'), k = i?.dataset.fx;
  if (k && (how !== 'dblclick' || i.type === 'range')) { FX[k] = FX_START[k]; fxChanged(); }
});
fxPage.addEventListener('click', e => {
  const d = e.target.dataset;
  if (d.fxp) fxPreset(d.fxp);
  if (d.fxw) fxWorld(d.fxw);
  if ('fxon' in d) { FX.on = +!FX.on; fxChanged(); }
  if ('fxcopy' in d) {
    const t = 'Chest Nut post: ' + (FX_SET.filter(([k, , rest]) => FX[k] !== rest).map(([k]) => `${k} ${FX[k]}`).join(', ') || 'off');
    navigator.clipboard.writeText(t).then(() => { e.target.textContent = 'Copied'; setTimeout(() => { e.target.textContent = 'Copy settings'; }, 1500); }, () => prompt('Copy this:', t));
  }
});
applyFx(); drawFx();
