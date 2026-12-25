// Drawing helpers: shapes, strokes with changing width, distance-field contours, and the PNG renderer.
import { mkdirSync, writeFileSync, readFileSync, existsSync, rmSync, readdirSync } from 'node:fs';
import { spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { join, dirname } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

export const root = join(dirname(fileURLToPath(import.meta.url)), '..');
export const obj = join(root, 'obj');
mkdirSync(obj, { recursive: true });

// ---------- browser ----------
const env = process.env;
const browser = [env['ProgramFiles(x86)'] + '/Microsoft/Edge/Application/msedge.exe', env.ProgramFiles + '/Microsoft/Edge/Application/msedge.exe',
  env.ProgramFiles + '/Google/Chrome/Application/chrome.exe'].find(p => existsSync(p));
if (!browser) { console.log('No Edge or Chrome found.'); process.exit(1); }

const cacheFile = join(obj, 'cache.json');
const cache = existsSync(cacheFile) ? JSON.parse(readFileSync(cacheFile, 'utf8')) : {};
// Renders HTML to a PNG. A picture whose page (and dep, the pictures in it) did not change is left alone.
export function shot(html, w, h, out, dep = '') {
  const key = out.slice(root.length + 1), hash = createHash('sha1').update(html + w + h + dep).digest('hex');
  if (cache[key] === hash && existsSync(out)) return hash;
  const page = join(obj, 'page.html');
  writeFileSync(page, '<!doctype html><meta charset="utf-8">' + html);
  if (existsSync(out)) rmSync(out);
  mkdirSync(dirname(out), { recursive: true });
  spawnSync(browser, ['--headless=new', '--disable-gpu', '--hide-scrollbars', '--no-first-run', '--allow-file-access-from-files',
    '--user-data-dir=' + join(obj, 'browser'), '--force-device-scale-factor=1',
    `--window-size=${w},${h}`, '--virtual-time-budget=4000', '--screenshot=' + out, pathToFileURL(page).href], { stdio: 'ignore', timeout: 90000 });
  if (!existsSync(out)) { console.log('FAILED ' + key); process.exit(1); }
  cache[key] = hash; writeFileSync(cacheFile, JSON.stringify(cache));
  console.log('wrote ' + key);
  return hash;
}

// ---------- fonts, all from ../fonts, which are our own ----------
const ttf = join(root, '../fonts/ttf'), files = {};
for (const d of readdirSync(ttf)) for (const n of readdirSync(join(ttf, d))) if (n.endsWith('.ttf')) files[n.slice(0, -4)] = join(ttf, d, n);
export function fontFile(name) { if (!files[name]) { console.log('NO FONT ' + name); process.exit(1); } return files[name]; }
export function font(name) {
  fontFile(name);
  return `@font-face{font-family:"${name}";src:url("${pathToFileURL(files[name]).href}")}`;
}
export function capHeight(name) {
  const b = readFileSync(files[name]), n = b.readUInt16BE(4), t = {};
  for (let i = 0; i < n; i++) t[b.toString('latin1', 12 + i * 16, 16 + i * 16)] = b.readUInt32BE(12 + i * 16 + 8);
  const em = b.readUInt16BE(t.head + 18), v = b.readUInt16BE(t['OS/2']);
  return v >= 2 && b.readInt16BE(t['OS/2'] + 88) > 0 ? b.readInt16BE(t['OS/2'] + 88) / em : .7;
}

// ---------- shapes ----------
export const f = n => +n.toFixed(2);
export const R = (x, y, w, h, c, r = 0, more = '') => `<rect x="${f(x)}" y="${f(y)}" width="${f(w)}" height="${f(h)}" fill="${c}"${r ? ` rx="${r}"` : ''} ${more}/>`;
export const C = (x, y, r, c, more = '') => `<circle cx="${f(x)}" cy="${f(y)}" r="${f(r)}" fill="${c}" ${more}/>`;
export const E = (x, y, rx, ry, c, more = '') => `<ellipse cx="${f(x)}" cy="${f(y)}" rx="${f(rx)}" ry="${f(ry)}" fill="${c}" ${more}/>`;
export const P = (d, c, more = '') => `<path d="${d}" fill="${c}" fill-rule="evenodd" ${more}/>`;
export const K = (d, c, w, more = '') => `<path d="${d}" fill="none" stroke="${c}" stroke-width="${w}" ${more}/>`;
export const at = (x, y, s, b, rot = 0) => `<g transform="translate(${f(x)} ${f(y)})${rot ? ` rotate(${f(rot)})` : ''} scale(${s})">${b}</g>`;
export const T = (x, y, s, t, font, c, more = '') => `<text x="${f(x)}" y="${f(y)}" font-size="${s}" font-family="${font}" fill="${c}" ${more}>${t}</text>`;
export const fit = (o, x, y, w, h) => { const s = Math.min(w / o.w, h / o.h); return at(x + (w - o.w * s) / 2, y + (h - o.h * s) / 2, f(s * 1000) / 1000, o.b); };
export const svg = (w, h, b, more = '') => `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${f(w)} ${f(h)}" ${more}>${b}</svg>`;
let ids = 0; export const id = () => 'i' + (++ids);
export const clip = (d, b, rule = 'evenodd') => { const i = id(); return `<clipPath id="${i}"><path d="${d}" clip-rule="${rule}"/></clipPath><g clip-path="url(#${i})">${b}</g>`; };
export const grad = (stops, x2 = 0, y2 = 1) => { const i = id(); return { d: `<linearGradient id="${i}" x1="0" y1="0" x2="${x2}" y2="${y2}">${stops.map(([o, c, a = 1]) => `<stop offset="${o}" stop-color="${c}" stop-opacity="${a}"/>`).join('')}</linearGradient>`, u: `url(#${i})` }; };
export const radial = stops => { const i = id(); return { d: `<radialGradient id="${i}">${stops.map(([o, c, a = 1]) => `<stop offset="${o}" stop-color="${c}" stop-opacity="${a}"/>`).join('')}</radialGradient>`, u: `url(#${i})` }; };
export const shadow = (dx, dy, blur, c, a) => { const i = id(); return { d: `<filter id="${i}" x="-20%" y="-20%" width="140%" height="150%"><feDropShadow dx="${dx}" dy="${dy}" stdDeviation="${blur}" flood-color="${c}" flood-opacity="${a}"/></filter>`, u: `filter="url(#${i})"` }; };

// Polygon whose corners are rounded by the third number of each point, or cut straight when cut is set.
export function poly(pts, ox = 0, oy = 0, s = 1, cut = false) {
  const n = pts.length, out = [];
  for (let i = 0; i < n; i++) {
    const [px, py] = pts[(i + n - 1) % n], [x, y, r = 0] = pts[i], [nx, ny] = pts[(i + 1) % n];
    const X = v => f(ox + v * s), Y = v => f(oy + v * s);
    if (!r) { out.push(`${i ? 'L' : 'M'}${X(x)} ${Y(y)}`); continue; }
    const la = Math.hypot(px - x, py - y), lb = Math.hypot(nx - x, ny - y);
    const ax = (px - x) / la, ay = (py - y) / la, bx = (nx - x) / lb, by = (ny - y) / lb;
    const ang = Math.acos(Math.max(-1, Math.min(1, ax * bx + ay * by))), d = cut ? r : r / Math.tan(ang / 2);
    out.push(`${i ? 'L' : 'M'}${X(x + ax * d)} ${Y(y + ay * d)}`);
    out.push(cut ? `L${X(x + bx * d)} ${Y(y + by * d)}` : `A${f(r * s)} ${f(r * s)} 0 0 ${ax * by - ay * bx < 0 ? 1 : 0} ${X(x + bx * d)} ${Y(y + by * d)}`);
  }
  return out.join('') + 'Z';
}
export const box = (x, y, w, h, r = 0) => [[x, y, r], [x + w, y, r], [x + w, y + h, r], [x, y + h, r]];
export const ringD = (cx, cy, r) => `M${f(cx - r)} ${f(cy)}A${f(r)} ${f(r)} 0 1 1 ${f(cx + r)} ${f(cy)}A${f(r)} ${f(r)} 0 1 1 ${f(cx - r)} ${f(cy)}Z`;
// Round G: ring R..r, open from y=-k down to the bar at y=bt, the bar is bh thick and starts at xb.
export function ringG(cx, cy, R, r, k, bt, bh, xb) {
  const q = (rad, y) => Math.sqrt(rad * rad - y * y), P = (x, y) => `${f(cx + x)} ${f(cy + y)}`;
  return `M${P(q(R, k), -k)}A${f(R)} ${f(R)} 0 1 0 ${P(q(R, bt), bt)}L${P(xb, bt)}L${P(xb, bt + bh)}L${P(q(r, bt + bh), bt + bh)}A${f(r)} ${f(r)} 0 1 1 ${P(q(r, k), -k)}Z`;
}

// ---------- center lines ----------
export function arc(cx, cy, rx, ry, a0, a1, n = 40) {
  const o = []; for (let i = 0; i <= n; i++) { const a = (a0 + (a1 - a0) * i / n) * Math.PI / 180; o.push([cx + rx * Math.cos(a), cy + ry * Math.sin(a)]); } return o;
}
export function bez(p, n = 24) { // [start, c1, c2, end, c1, c2, end...]
  const o = [p[0]];
  for (let i = 1; i < p.length; i += 3) { const a = p[i - 1], b = p[i], c = p[i + 1], d = p[i + 2];
    for (let j = 1; j <= n; j++) { const t = j / n, u = 1 - t; o.push([0, 1].map(k => u * u * u * a[k] + 3 * u * u * t * b[k] + 3 * u * t * t * c[k] + t * t * t * d[k])); } }
  return o;
}
export const line = (pts, closed) => pts.map((p, i) => (i ? 'L' : 'M') + f(p[0]) + ' ' + f(p[1])).join('') + (closed ? 'Z' : '');
// Outline of a stroke whose width is w(t, vertical part of the direction).
export function vstroke(pts, w) {
  const a = [], b = [], n = pts.length;
  pts.forEach((p, i) => { const q = pts[Math.max(0, i - 1)], r = pts[Math.min(n - 1, i + 1)], l = Math.hypot(r[0] - q[0], r[1] - q[1]) || 1, tx = (r[0] - q[0]) / l, ty = (r[1] - q[1]) / l, h = (typeof w === 'number' ? w : w(i / (n - 1), Math.abs(ty))) / 2;
    a.push([p[0] - ty * h, p[1] + tx * h]); b.unshift([p[0] + ty * h, p[1] - tx * h]); });
  return line([...a, ...b], true);
}
// S as two bowls, w thick, 100 high, bowls rx wide.
export const sLine = (w, rx, a = 25, h = 100) => { const r = (h - w) / 4, x = rx + w / 2; return [...arc(x, w / 2 + r, rx, r, -a, -270), ...arc(x, h - w / 2 - r, rx, r, -90, 180 - a).slice(1)]; };

// ---------- fields ----------
export const segs = lines => lines.flatMap(l => l.slice(1).map((p, i) => [...l[i], ...p]));
export const dist = (S, x, y) => { let m = 1e9; for (const [a, b, c, d] of S) { const u = c - a, v = d - b, q = u * u + v * v; let t = q ? ((x - a) * u + (y - b) * v) / q : 0; t = t < 0 ? 0 : t > 1 ? 1 : t; const e = x - a - t * u, g = y - b - t * v, k = e * e + g * g; if (k < m) m = k; } return Math.sqrt(m); };
export const smin = (a, b, k) => { const h = Math.max(k - Math.abs(a - b), 0) / k; return Math.min(a, b) - h * h * k / 4; };
export function grid(fn, x0, y0, x1, y1, st) {
  const nx = Math.ceil((x1 - x0) / st) + 1, ny = Math.ceil((y1 - y0) / st) + 1, v = new Float32Array(nx * ny);
  for (let j = 0; j < ny; j++) for (let i = 0; i < nx; i++) v[j * nx + i] = fn(x0 + i * st, y0 + j * st);
  return { nx, ny, v, x0, y0, st };
}
// Smooth closed outline of everything below iso.
export function contour({ nx, ny, v, x0, y0, st }, iso) {
  const val = (i, j) => i <= 0 || j <= 0 || i >= nx - 1 || j >= ny - 1 ? 1e3 : v[j * nx + i] - iso, adj = new Map(), pt = new Map();
  const edge = (i, j, ver) => { const k = (j * nx + i) * 2 + ver; if (!pt.has(k)) { const a = val(i, j), b = ver ? val(i, j + 1) : val(i + 1, j), t = Math.min(1, Math.max(0, a / (a - b))); pt.set(k, [x0 + (i + (ver ? 0 : t)) * st, y0 + (j + (ver ? t : 0)) * st]); } return k; };
  const link = (a, b) => { for (const [p, q] of [[a, b], [b, a]]) adj.has(p) ? adj.get(p).push(q) : adj.set(p, [q]); };
  for (let j = 0; j < ny - 1; j++) for (let i = 0; i < nx - 1; i++) {
    const c = (val(i, j) < 0) | (val(i + 1, j) < 0) << 1 | (val(i + 1, j + 1) < 0) << 2 | (val(i, j + 1) < 0) << 3; if (!c || c === 15) continue;
    const t = () => edge(i, j, 0), b = () => edge(i, j + 1, 0), l = () => edge(i, j, 1), r = () => edge(i + 1, j, 1);
    if (c === 1 || c === 14) link(l(), t()); else if (c === 2 || c === 13) link(t(), r()); else if (c === 4 || c === 11) link(r(), b()); else if (c === 8 || c === 7) link(l(), b());
    else if (c === 3 || c === 12) link(l(), r()); else if (c === 6 || c === 9) link(t(), b()); else if (c === 5) { link(l(), t()); link(r(), b()); } else { link(t(), r()); link(l(), b()); }
  }
  const seen = new Set(); let d = '';
  for (const s of adj.keys()) { if (seen.has(s)) continue; const loop = []; let k = s;
    while (k !== undefined) { seen.add(k); loop.push(pt.get(k)); k = adj.get(k).find(q => !seen.has(q)); }
    if (loop.length < 6) continue;
    const m = i => { const a = loop[i % loop.length], b = loop[(i + 1) % loop.length]; return `${f((a[0] + b[0]) / 2)} ${f((a[1] + b[1]) / 2)}`; };
    d += 'M' + m(0); for (let i = 1; i <= loop.length; i++) d += `Q${f(loop[i % loop.length][0])} ${f(loop[i % loop.length][1])} ${m(i)}`; d += 'Z'; }
  return d;
}

// ---------- numbers ----------
export function rng(a) { return () => { a |= 0; a = a + 0x6D2B79F5 | 0; let t = Math.imul(a ^ a >>> 15, 1 | a); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; }; }
const h2 = (x, y) => { const s = Math.sin(x * 127.1 + y * 311.7) * 43758.5453; return s - Math.floor(s); };
export function noise(x, y) { const i = Math.floor(x), j = Math.floor(y), s = t => t * t * (3 - 2 * t), u = s(x - i), v = s(y - j); return (h2(i, j) * (1 - u) + h2(i + 1, j) * u) * (1 - v) + (h2(i, j + 1) * (1 - u) + h2(i + 1, j + 1) * u) * v; }
export const range = (n, fn) => Array.from({ length: n }, (_, i) => fn(i));
export const rgb = c => [1, 3, 5].map(i => parseInt(c.slice(i, i + 2), 16));
export const mix = (a, b, t) => '#' + rgb(a).map((v, i) => Math.round(v + (rgb(b)[i] - v) * t).toString(16).padStart(2, '0')).join('');
export function contrast(a, b) { const l = c => { const [r, g, u] = rgb(c).map(v => (v /= 255) <= .03928 ? v / 12.92 : ((v + .055) / 1.055) ** 2.4); return .2126 * r + .7152 * g + .0722 * u; }, x = l(a), y = l(b); return (Math.max(x, y) + .05) / (Math.min(x, y) + .05); }
