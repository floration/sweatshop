// Post processing, the Post tab of the dev panel. Layers over the interface art but under text and
// items (see the z-index note in style.css); none of them exist for the mouse. A layer whose sliders are all at rest is not drawn at all.
const FX_KEY = 'chestnut.fx';
// key, name, at rest, min, max, step, unit
const FX_LIST = [
  ['Color'],
  ['bright', 'Brightness', 1, 0.4, 1.8, 0.02, '%'], ['contrast', 'Contrast', 1, 0.4, 2, 0.02, '%'], ['gamma', 'Gamma', 1, 0.5, 2, 0.02, ''],
  ['sat', 'Saturation', 1, 0, 2.5, 0.05, '%'], ['hue', 'Hue', 0, -180, 180, 2, '°'], ['sepia', 'Sepia', 0, 0, 1, 0.02, '%'],
  ['tint', 'Tint', 0, 0, 0.8, 0.02, '%'], ['tintc', 'Tint color', 2, 0, 127, 1, 'color'],
  ['Lens'],
  ['bloom', 'Bloom', 0, 0, 2, 0.05, '%'], ['bloomcut', 'Bloom from', 0.5, 0, 0.9, 0.02, '%'], ['bloomsize', 'Bloom size', 8, 1, 30, 1, 'px'],
  ['chroma', 'Color split', 0, 0, 8, 0.5, 'px'], ['sharp', 'Sharpen', 0, 0, 1.5, 0.05, '%'], ['blur', 'Blur', 0, 0, 5, 0.1, 'px'],
  ['vig', 'Vignette', 0, 0, 1, 0.02, '%'], ['vigsize', 'Vignette from', 0.5, 0, 0.95, 0.02, '%'],
  ['Old hardware'],
  ['levels', 'Color steps', 0, 0, 16, 1, 'steps'], ['dither', 'Dither', 0, 0, 1, 0.02, '%'],
  ['scan', 'Scanlines', 0, 0, 1, 0.02, '%'], ['scansize', 'Line height', 3, 2, 8, 1, 'px'], ['mask', 'Phosphor mask', 0, 0, 1, 0.02, '%'],
  ['tube', 'Tube corners', 0, 0, 120, 2, 'px'], ['roll', 'Rolling bar', 0, 0, 1, 0.02, '%'],
  ['Moving'],
  ['grain', 'Grain', 0, 0, 1, 0.02, '%'], ['grainsize', 'Grain size', 1, 1, 5, 1, 'px'], ['torch', 'Torch flicker', 0, 0, 1, 0.02, '%'],
];
const FX_SET = FX_LIST.filter(f => f.length > 1), FX_REST = Object.fromEntries(FX_SET.map(f => [f[0], f[2]]));
const FX_PRESETS = {
  Off: {},
  Dungeon: { bright: 0.94, contrast: 1.16, sat: 0.85, tint: 0.1, tintc: 9, bloom: 0.5, bloomcut: 0.5, bloomsize: 12, vig: 0.75, vigsize: 0.42, grain: 0.16, torch: 0.5 },
  'CRT monitor': { bright: 1.18, contrast: 1.08, sat: 1.15, bloom: 0.5, bloomcut: 0.4, bloomsize: 5, chroma: 0.5, vig: 0.45, vigsize: 0.55, scan: 0.34, scansize: 3, mask: 0.3, tube: 36, roll: 0.12 },
  'VHS rental': { bright: 1.05, contrast: 0.92, sat: 1.3, hue: -6, bloom: 0.4, bloomcut: 0.45, bloomsize: 8, chroma: 1.5, blur: 0.3, scan: 0.14, scansize: 4, grain: 0.2, grainsize: 2, vig: 0.3, roll: 0.4 },
  'Silent film': { contrast: 1.25, sat: 0, sepia: 0.4, bloom: 0.35, bloomcut: 0.5, bloomsize: 10, vig: 0.85, vigsize: 0.4, grain: 0.42, grainsize: 2, torch: 0.6 },
  'Bad video card': { contrast: 1.1, sat: 1.25, levels: 5, dither: 0.8, scan: 0.12, scansize: 2 },
};
const FX = { ...FX_REST, on: 1 };
function fxTake(o) { for (const [k, , , lo, hi] of FX_SET) if (Number.isFinite(o[k])) FX[k] = Math.min(hi, Math.max(lo, o[k])); }
try { const o = JSON.parse(localStorage.getItem(FX_KEY)); if (o) { fxTake(o); if (o.on === 0) FX.on = 0; } } catch {}
const saveFx = () => { try { localStorage.setItem(FX_KEY, JSON.stringify(FX)); } catch {} };

// bottom to top
const fxLayer = {};
for (const n of ['dither', 'color', 'lens', 'tint', 'mask', 'scan', 'roll', 'grain', 'torch', 'vig', 'tube']) {
  const d = fxLayer[n] = document.createElement('div');
  d.className = 'fx'; d.id = 'fx-' + n; d.hidden = true; d.setAttribute('aria-hidden', 'true');
  document.body.append(d);
}
const fxSvg = document.createElement('div');
fxSvg.innerHTML = '<svg width="0" height="0" style="position:absolute" aria-hidden="true"><filter id="fxf" x="0" y="0" width="100%" height="100%" color-interpolation-filters="sRGB"></filter></svg>';
document.body.append(fxSvg);

// black and white dots whose strength is in the alpha, so they lighten and darken evenly
function fxDots(n, f) {
  const c = document.createElement('canvas'), g = c.getContext('2d'); c.width = c.height = n;
  const im = g.createImageData(n, n);
  for (let i = 0; i < n * n; i++) { const v = f(i % n, Math.floor(i / n)); im.data.fill(v > 0 ? 255 : 0, i * 4, i * 4 + 3); im.data[i * 4 + 3] = Math.abs(v) * 255; }
  g.putImageData(im, 0, 0);
  return `url(${c.toDataURL()})`;
}
const FX_BAYER = [0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5];
let fxDrawn = false;

function fxLens() {
  let s = '', at = 'SourceGraphic', n = 0;
  const add = (tag, more = '', inner = '') => { const to = 'r' + n++; s += `<${tag} in="${at}" result="${to}" ${more}>${inner}</${tag}>`; return at = to; };
  const each = a => ['R', 'G', 'B'].map(c => `<feFunc${c} ${a}/>`).join('');
  if (FX.gamma !== 1) add('feComponentTransfer', '', each(`type="gamma" exponent="${1 / FX.gamma}"`));
  if (FX.blur) add('feGaussianBlur', `stdDeviation="${FX.blur}" edgeMode="duplicate"`);
  if (FX.sharp) { const k = FX.sharp; add('feConvolveMatrix', `order="3" preserveAlpha="true" edgeMode="duplicate" divisor="1" kernelMatrix="0 ${-k} 0 ${-k} ${1 + 4 * k} ${-k} 0 ${-k} 0"`); }
  if (FX.chroma) {
    const base = at, only = i => { at = base; return add('feColorMatrix', `type="matrix" values="${[0, 1, 2].map(r => [0, 1, 2, 3, 4].map(c => +(r === i && c === i)).join(' ')).join(' ')} 0 0 0 1 0"`); };
    only(0); const r = add('feOffset', `dx="${-FX.chroma}"`); const g = only(1); only(2); add('feOffset', `dx="${FX.chroma}"`);
    add('feBlend', `mode="screen" in2="${g}"`); add('feBlend', `mode="screen" in2="${r}"`);
  }
  if (FX.bloom) {
    const base = at, t = FX.bloomcut, b = FX.bloom;
    add('feComponentTransfer', '', each(`type="linear" slope="${1 / (1 - t)}" intercept="${-t / (1 - t)}"`));
    add('feGaussianBlur', `stdDeviation="${FX.bloomsize}" edgeMode="duplicate"`);
    add('feColorMatrix', `type="matrix" values="${b} 0 0 0 0 0 ${b} 0 0 0 0 0 ${b} 0 0 0 0 0 1 0"`);
    add('feBlend', `mode="screen" in2="${base}"`);
  }
  if (FX.levels >= 2) add('feComponentTransfer', '', each(`type="discrete" tableValues="${Array.from({ length: FX.levels }, (_, i) => i / (FX.levels - 1)).join(' ')}"`));
  return s;
}
function applyFx() {
  const L = fxLayer, show = (n, v) => { L[n].hidden = !(FX.on && v); return !L[n].hidden; }, tidy = v => +v.toFixed(3);
  if (!fxDrawn && FX.on && (FX.grain || FX.dither)) {
    fxDrawn = true;
    L.grain.style.backgroundImage = fxDots(256, () => Math.random() * 2 - 1);
    L.dither.style.backgroundImage = fxDots(4, (x, y) => (FX_BAYER[y * 4 + x] + 0.5) / 8 - 1);
  }
  // dither goes in before the color steps, that is what makes it a dither. One step is as strong as it needs to be.
  show('dither', FX.dither); L.dither.style.opacity = tidy(FX.dither * (FX.levels >= 2 ? 0.7 / (FX.levels - 1) : 0.15));
  const c = [];
  if (FX.bright !== 1) c.push(`brightness(${FX.bright})`);
  if (FX.contrast !== 1) c.push(`contrast(${FX.contrast})`);
  if (FX.sat !== 1) c.push(`saturate(${FX.sat})`);
  if (FX.hue) c.push(`hue-rotate(${FX.hue}deg)`);
  if (FX.sepia) c.push(`sepia(${FX.sepia})`);
  if (show('color', c.length)) L.color.style.backdropFilter = c.join(' ');
  const lens = fxLens();
  if (show('lens', lens)) {
    const f = fxSvg.querySelector('filter'), id = 'fxf' + (fxLens.n = (fxLens.n || 0) + 1);     // a new name each time, or the browser keeps the old look
    f.innerHTML = lens; f.id = id; L.lens.style.backdropFilter = `url(#${id})`;
  }
  // what popups use on their own board
  document.documentElement.style.setProperty('--fxall', FX.on && [...c, lens && L.lens.style.backdropFilter].filter(Boolean).join(' ') || 'none');
  show('tint', FX.tint); L.tint.style.opacity = FX.tint; L.tint.style.background = PALETTE[FX.tintc];
  show('mask', FX.mask); L.mask.style.opacity = FX.mask;
  show('scan', FX.scan); L.scan.style.opacity = FX.scan; L.scan.style.setProperty('--h', FX.scansize + 'px');
  show('roll', FX.roll); L.roll.style.opacity = tidy(FX.roll * 0.5);
  show('grain', FX.grain); L.grain.style.opacity = tidy(FX.grain * 0.5); L.grain.style.backgroundSize = 256 * FX.grainsize + 'px';
  show('torch', FX.torch); L.torch.style.opacity = tidy(FX.torch * 0.15);
  show('vig', FX.vig); L.vig.style.opacity = FX.vig; L.vig.style.setProperty('--from', FX.vigsize * 100 + '%');
  show('tube', FX.tube); L.tube.style.setProperty('--r', FX.tube + 'px');
  fxTick();
}
// grain jumps about, the torch breathes; the clock only runs while one of them is on
const fxStill = matchMedia('(prefers-reduced-motion: reduce)').matches;
let fxClock = 0;
function fxTick() {
  const want = FX.on && !fxStill && (FX.grain || FX.torch);
  if (!want) { clearInterval(fxClock); fxClock = 0; return; }
  if (!fxClock) fxClock = setInterval(fxTick, 80);
  if (document.hidden) return;
  if (FX.grain) fxLayer.grain.style.backgroundPosition = `${Math.floor(Math.random() * 256)}px ${Math.floor(Math.random() * 256)}px`;
  if (FX.torch) { const t = performance.now() / 1000; fxLayer.torch.style.opacity = (FX.torch * (0.16 + 0.07 * Math.sin(t * 2.1) + 0.05 * Math.sin(t * 5.3 + 1) + 0.03 * Math.sin(t * 9.7))).toFixed(3); }
}

// ---- the tab
const fxPage = devEl.querySelector('[data-page=post]');
fxPage.innerHTML = `<div class="caps wrap">${Object.keys(FX_PRESETS).map(p => `<button data-fxp="${p}">${p}</button>`).join('')}</div>
  <div class="list">${FX_LIST.map(f => f.length === 1 ? `<h4>${f[0]}</h4>` : `<label>${f[1]} <input type="range" min="${f[3]}" max="${f[4]}" step="${f[5]}" data-fx="${f[0]}"><output></output></label>`).join('')}</div>
  <div class="caps"><button data-fxon></button><button data-fxcopy>Copy settings</button></div>
  <p>Double click a slider to put it back.</p>`;
function drawFx() {
  for (const [k, , , , , , unit] of FX_SET) {
    const i = fxPage.querySelector(`[data-fx=${k}]`), o = i.nextElementSibling, v = FX[k];
    i.value = v;
    o.textContent = unit === '%' ? Math.round(v * 100) + '%' : unit === 'color' ? '' : unit === 'steps' ? (v < 2 ? 'off' : v) : v + unit;
    if (unit === 'color') o.style.background = PALETTE[v];
  }
  for (const b of fxPage.querySelectorAll('[data-fxp]')) { const p = { ...FX_REST, ...FX_PRESETS[b.dataset.fxp] }; b.setAttribute('aria-pressed', FX_SET.every(([k]) => FX[k] === p[k])); }
  fxPage.querySelector('[data-fxon]').textContent = FX.on ? 'Turn off to compare' : 'Turn back on';
}
const fxChanged = () => { applyFx(); saveFx(); drawFx(); };
function fxPreset(name) { Object.assign(FX, FX_REST, FX_PRESETS[name], { on: 1 }); fxChanged(); }
fxPage.addEventListener('input', e => { FX[e.target.dataset.fx] = +e.target.value; FX.on = 1; fxChanged(); });
fxPage.addEventListener('dblclick', e => { const k = e.target.dataset.fx; if (k) { FX[k] = FX_REST[k]; fxChanged(); } });
fxPage.addEventListener('click', e => {
  const d = e.target.dataset;
  if (d.fxp) fxPreset(d.fxp);
  if ('fxon' in d) { FX.on = +!FX.on; fxChanged(); }
  if ('fxcopy' in d) {
    const t = 'Chest Nut post: ' + (FX_SET.filter(([k, , rest]) => FX[k] !== rest).map(([k]) => `${k} ${FX[k]}`).join(', ') || 'off');
    navigator.clipboard.writeText(t).then(() => { e.target.textContent = 'Copied'; setTimeout(() => { e.target.textContent = 'Copy settings'; }, 1500); }, () => prompt('Copy this:', t));
  }
});
applyFx(); drawFx();
