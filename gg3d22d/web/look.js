// The Settings window: theme, colors, font and text size. Only changes the app, never the baked files.
import { $, api, clamp, log } from './state.js';

// A theme is four colors; everything else is mixed from them.
export const THEMES = {
  slate: { label: 'Slate', bg: '#20242a', panel: '#282c36', fg: '#d9dade', acc: '#e8a045' },
  paper: { label: 'Paper', bg: '#e3dbd0', panel: '#ece5de', fg: '#2c2b30', acc: '#c8702c' },
  charcoal: { label: 'Charcoal', bg: '#141417', panel: '#1d1e22', fg: '#e6e4dc', acc: '#e0a040' },
  midnight: { label: 'Midnight', bg: '#0d1220', panel: '#151c2f', fg: '#dbe4f5', acc: '#6fb3ff' },
  jungle: { label: 'Jungle', bg: '#10160f', panel: '#1a2318', fg: '#e2e8d3', acc: '#a9c64a' },
  black: { label: 'Black', bg: '#000000', panel: '#0a0a0a', fg: '#ffffff', acc: '#ff5f4a' },
  light: { label: 'Light', bg: '#e4e6ea', panel: '#f2f3f5', fg: '#1c1e22', acc: '#2f6fd0' },
  win95: { label: 'Gray 95', bg: '#b4b4b4', panel: '#c0c0c0', fg: '#000000', acc: '#000080' },
};
const FONTS = [['Determination', 'Determination', 'Sharpest at 12 or 24.'], ['Minecraftia', 'Minecraftia', 'Sharpest at 8, 16 or 24.'], ['W95font', 'W95font', 'Sharpest at 12 or 24.'], ['MS Sans Serif Pixel', 'MS Sans Serif', '']];
const SWATCHES = ['#e8a045', '#e6c84f', '#a9c64a', '#5fbf77', '#3fb8a8', '#4cb8e0', '#5b8def', '#7d78e8', '#b07be8', '#e673b4', '#e5645a', '#b8bcc6'];
const KEYS = ['bg', 'panel', 'fg', 'acc'], colorsOf = o => Object.fromEntries(KEYS.map(k => [k, o[k]]));
const DEFAULT = { theme: 'slate', font: 'Determination', size: 12, userFont: '' };
// base: the picked colors. colors: what is shown, which is base with the theme color (acc) washed over it by tint %. folds: which groups are open.
export const look = { ...DEFAULT, v: 2, tint: 0, base: colorsOf(THEMES.slate), colors: colorsOf(THEMES.slate), folds: {} };
export const drawn = { field: '#1f232a', dim: '#9a9ca3', font: 'Determination, sans-serif' }; // for the preview canvas

const rgb = h => [1, 3, 5].map(i => parseInt(h.slice(i, i + 2), 16));
const hex = c => '#' + c.map(v => Math.round(clamp(v, 0, 255)).toString(16).padStart(2, '0')).join('');
const mix = (a, b, k) => { const A = rgb(a), B = rgb(b); return hex(A.map((v, i) => v + (B[i] - v) * k)); };
const lum = h => { const [r, g, b] = rgb(h).map(v => (v /= 255) <= 0.03928 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4)); return 0.2126 * r + 0.7152 * g + 0.0722 * b; };
export const contrast = (a, b) => { const x = lum(a), y = lum(b); return (Math.max(x, y) + 0.05) / (Math.min(x, y) + 0.05); };
// push a color toward white or black until it can be read on the given background
function readable(c, on, want = 4.5) { const to = contrast('#ffffff', on) > contrast('#000000', on) ? '#ffffff' : '#000000'; let o = c; for (let k = 0; k <= 1 && contrast(o, on) < want; k += 0.05) o = mix(c, to, k); return o; }

// moves a gray toward the hue of the theme color without making it lighter or darker
export function tinted(base, tint) {
  const a = rgb(base.acc), gray = a[0] * 0.213 + a[1] * 0.715 + a[2] * 0.072, wash = (h, k) => hex(rgb(h).map((v, i) => v + (a[i] - gray) * k * tint / 100));
  return { ...base, bg: wash(base.bg, 0.2), panel: wash(base.panel, 0.24) };
}
export function palette({ bg, panel, fg, acc }) {
  const dark = lum(panel) < 0.2, box = mix(panel, fg, 0.045), text = (c, want) => readable(readable(c, box, want), bg, want);
  return {
    dark, bg, panel, box, fg, acc, sh: lum(bg) < 0.001 ? mix(panel, fg, 0.2) : dark ? '#000000' : mix(bg, '#000000', 0.32),
    field: dark ? mix(bg, '#000000', 0.12) : mix(panel, '#ffffff', 0.75), line: mix(panel, fg, dark ? 0.13 : 0.28), btn: mix(panel, fg, dark ? 0.12 : 0.1),
    dim: text(mix(fg, panel, 0.36)), acct: text(acc), onacc: contrast('#ffffff', acc) > contrast('#17130a', acc) ? '#ffffff' : '#17130a',
    ok: readable('#6fcf7f', box), warn: readable('#e8c24a', box), err: readable('#ef6a6a', box),
  };
}

let changed = () => {};
const quote = n => '"' + n.replace(/["\\]/g, '') + '"';
export function applyLook() {
  look.colors = tinted(look.base, look.tint); const p = palette(look.colors), st = document.documentElement.style;
  for (const [k, v] of Object.entries(p)) if (k !== 'dark') st.setProperty('--' + k, v);
  const family = `${quote(look.font === 'user' ? 'UserFont' : look.font)}, "Segoe UI", sans-serif`;
  st.setProperty('--font', family); st.setProperty('--fs', look.size + 'px'); st.colorScheme = p.dark ? 'dark' : 'light';
  Object.assign(drawn, { field: p.field, dim: contrast(p.dim, p.field) >= 4.5 ? p.dim : readable(p.dim, p.field), font: family });
  api(`frame?dark=${p.dark ? 1 : 0}&bg=${p.bg.slice(1)}`).catch(() => {}); // title bar and window background
  document.fonts.load(`${look.size}px ${family}`).then(() => changed(), () => changed());
  syncDialog(); changed();
}
function syncDialog() {
  for (const k of KEYS) $('lk_' + k).value = look.colors[k]; $('lkTint').value = look.tint;
  for (const b of $('lkSwatches').children) { b.classList.toggle('on', b.dataset.c === look.base.acc.toLowerCase()); b.setAttribute('aria-pressed', b.dataset.c === look.base.acc.toLowerCase()); }
  document.querySelectorAll('#themes button').forEach(b => { b.classList.toggle('on', b.dataset.t === look.theme); b.setAttribute('aria-pressed', b.dataset.t === look.theme); });
  $('lkFont').value = look.font; $('lkSize').value = $('lkSizeR').value = look.size;
  const f = FONTS.find(x => x[0] === look.font); $('lkHint').textContent = f ? f[2] : '';
}
function fillFonts(installed) {
  const group = (label, list) => { const g = document.createElement('optgroup'); g.label = label; g.append(...list.map(([v, t]) => new Option(t, v))); return g; };
  $('lkFont').replaceChildren(group('Built in', FONTS));
  if (look.userFont) $('lkFont').append(group('Loaded from file', [['user', look.userFont]]));
  if (installed.length) $('lkFont').append(group('Installed on this PC', installed.map(n => [n, n])));
}
let installed = [], save = () => {};
export function setTheme(id) { look.theme = id; look.base = colorsOf(THEMES[id]); look.tint = 0; applyLook(); save(); }
export function setThemeColor(c, tint = look.tint) { look.theme = 'custom'; look.base = { ...look.base, acc: c.toLowerCase() }; look.tint = clamp(+tint || 0, 0, 100); applyLook(); save(); }
export function setFont(name) { look.font = name; applyLook(); save(); }
export function setSize(n) { look.size = clamp(Math.round(+n) || 12, 8, 24); applyLook(); save(); }
// How far the middle of the capitals sits from the middle of the line, in em (+ = too high).
export function capOffset(family) {
  const x = document.createElement('canvas').getContext('2d'); x.font = `200px ${quote(family)}`; const m = x.measureText('H');
  return { cap: (m.actualBoundingBoxAscent - m.actualBoundingBoxDescent) / 200, off: ((m.actualBoundingBoxAscent - m.actualBoundingBoxDescent) - (m.fontBoundingBoxAscent - m.fontBoundingBoxDescent)) / 400 };
}
// Some pixel fonts place their letters far above or below the line, which cuts them off in buttons. Measure and correct.
async function addFont(family, buf) {
  const drop = n => { for (const o of [...document.fonts]) if (o.family.replace(/"/g, '') === n) document.fonts.delete(o); };
  const raw = await new FontFace('FontProbe', buf).load(); drop('FontProbe'); document.fonts.add(raw);
  const { cap, off } = capOffset('FontProbe'), opt = {}; drop('FontProbe');
  if (Math.abs(off) > 0.08) { const d = Math.max(0, (1.25 - cap) / 2), pct = v => Math.max(0, v * 100).toFixed(1) + '%'; Object.assign(opt, { ascentOverride: pct(cap + d), descentOverride: pct(d), lineGapOverride: '0%' }); }
  const f = await new FontFace(family, buf, opt).load(); drop(family); document.fonts.add(f);
}
const addUserFont = buf => addFont('UserFont', buf);
export async function loadFontFile(file) {
  const buf = await file.arrayBuffer();
  try { await addUserFont(buf); } catch { log(`${file.name} is not a font this app can read.`, 'err'); $('lkHint').textContent = 'That file could not be read as a font.'; return false; }
  await api('font', buf); // kept with the settings, so the original file can move or disappear
  look.userFont = file.name.replace(/\.[^.]+$/, ''); fillFonts(installed); setFont('user'); return true;
}

// Called once at startup. saved: the look part of settings.json, if any.
export async function initLook(saved, onChange, onSave) {
  changed = onChange; save = onSave;
  const s = saved || {}, okHex = v => /^#[0-9a-f]{6}$/i.test(v);
  const good = o => o && KEYS.every(k => okHex(o[k])); if (s.folds && typeof s.folds === 'object') look.folds = { ...s.folds };
  if (s.theme === 'charcoal' && s.v !== 2) s.theme = DEFAULT.theme; // charcoal used to be the default and was saved without anyone picking it
  if (THEMES[s.theme]) { look.theme = s.theme; look.base = colorsOf(THEMES[s.theme]); look.tint = 0; }
  else if (s.theme === 'custom' && (good(s.base) || good(s.colors))) { look.theme = 'custom'; look.base = colorsOf(good(s.base) ? s.base : s.colors); look.tint = good(s.base) ? clamp(+s.tint || 0, 0, 100) : 0; }
  await addFont('Minecraftia', await (await fetch('/minecraftia.ttf')).arrayBuffer());
  if (s.size) look.size = clamp(+s.size || 12, 8, 24);
  if (s.userFont) try { await addUserFont(await (await api('font', null, 'GET')).arrayBuffer()); look.userFont = String(s.userFont); } catch { log('The font loaded from a file is gone; using Determination.', 'warn'); }
  if (typeof s.font === 'string' && (s.font !== 'user' || look.userFont)) look.font = s.font;
  try { installed = (await (await api('fonts', null, 'GET')).json()).sort((a, b) => a.localeCompare(b)); } catch { installed = []; }
  fillFonts(installed);
  if (![...$('lkFont').options].some(o => o.value === look.font)) { log(`The font "${look.font}" is no longer installed; using Determination.`, 'warn'); look.font = DEFAULT.font; }

  $('themes').replaceChildren(...Object.entries(THEMES).map(([id, t]) => {
    const b = document.createElement('button'), s1 = document.createElement('i'); b.dataset.t = id; b.append(s1, t.label);
    s1.style.background = `linear-gradient(90deg, ${t.bg} 0 34%, ${t.panel} 34% 67%, ${t.acc} 67%)`; b.onclick = () => setTheme(id); return b;
  }));
  $('lkSwatches').replaceChildren(...SWATCHES.map(c => { const b = document.createElement('button'); b.dataset.c = b.title = c; b.style.background = c; b.onclick = () => setThemeColor(c); return b; }));
  $('lk_acc').oninput = () => setThemeColor($('lk_acc').value); $('lkTint').oninput = () => setThemeColor(look.base.acc, $('lkTint').value);
  for (const k of ['bg', 'panel', 'fg']) $('lk_' + k).oninput = () => { look.theme = 'custom'; look.base = { ...look.colors, [k]: $('lk_' + k).value }; look.tint = 0; applyLook(); save(); }; // the exact color picked, so the tint is folded in first
  $('lkFont').onchange = () => setFont($('lkFont').value);
  $('lkSizeR').oninput = () => setSize($('lkSizeR').value); $('lkSize').onchange = () => setSize($('lkSize').value);
  $('lkFile').onchange = async e => { const f = e.target.files[0]; if (f) try { await loadFontFile(f); } catch (err) { log('Font could not be saved: ' + err.message, 'err'); } e.target.value = ''; };
  $('lkReset').onclick = () => { look.font = DEFAULT.font; look.size = DEFAULT.size; setTheme(DEFAULT.theme); };
  document.querySelectorAll('details').forEach(e => { // folded groups stay folded
    const key = e.id || e.querySelector('summary').textContent.trim(); if (typeof look.folds[key] === 'boolean') e.open = look.folds[key];
    e.querySelector('summary').onclick = () => { look.folds[key] = !e.open; save(); };
  });
  const d = $('look');
  $('openLook').onclick = () => d.showModal(); $('lkClose').onclick = () => d.close();
  d.addEventListener('mousedown', e => { if (e.target !== d) return; const r = d.getBoundingClientRect(); if (e.clientX < r.left || e.clientX > r.right || e.clientY < r.top || e.clientY > r.bottom) d.close(); });
  applyLook();
}
