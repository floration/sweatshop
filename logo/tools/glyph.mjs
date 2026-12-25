// Reads letter outlines out of our own TrueType files, so letters can be bent, cut and lit as shapes.
import { readFileSync } from 'node:fs';
import { f, fontFile, id } from './lib.mjs';

const loaded = {};
function open(name) {
  if (loaded[name]) return loaded[name];
  const b = readFileSync(fontFile(name)), t = {};
  for (let i = 0; i < b.readUInt16BE(4); i++) t[b.toString('latin1', 12 + i * 16, 16 + i * 16)] = b.readUInt32BE(12 + i * 16 + 8);
  const long = b.readInt16BE(t.head + 50), nH = b.readUInt16BE(t.hhea + 34), map = {};
  for (let i = 0; i < b.readUInt16BE(t.cmap + 2); i++) { const o = t.cmap + b.readUInt32BE(t.cmap + 4 + i * 8 + 4); if (b.readUInt16BE(o) !== 4) continue;
    const n = b.readUInt16BE(o + 6) / 2; for (let s = 0; s < n; s++) { const e = b.readUInt16BE(o + 14 + s * 2), a = b.readUInt16BE(o + 16 + n * 2 + s * 2), d = b.readUInt16BE(o + 16 + n * 4 + s * 2), rp = o + 16 + n * 6 + s * 2, r = b.readUInt16BE(rp);
      for (let c = a; c <= e && c < 0xffff; c++) { let g = r ? b.readUInt16BE(rp + r + (c - a) * 2) : c; if (g || !r) g = (g + d) & 0xffff; map[c] = g; } } }
  const loc = g => t.glyf + (long ? b.readUInt32BE(t.loca + g * 4) : b.readUInt16BE(t.loca + g * 2) * 2);
  const glyph = ch => { const g = map[ch.codePointAt(0)] || 0, adv = b.readUInt16BE(t.hmtx + Math.min(g, nH - 1) * 4); let p = loc(g); if (p === loc(g + 1)) return { adv, C: [] };
    const n = b.readInt16BE(p); if (n < 0) { console.log(`COMPOSITE ${name} ${ch}`); return { adv, C: [] }; } p += 10;
    const ends = []; for (let i = 0; i < n; i++, p += 2) ends.push(b.readUInt16BE(p)); p += 2 + b.readUInt16BE(p);
    const m = ends[n - 1] + 1, F = []; while (F.length < m) { const v = b[p++]; F.push(v); if (v & 8) for (let r = b[p++]; r > 0; r--) F.push(v); }
    const co = (sh, same) => { let v = 0; return F.map(q => { if (q & sh) v += q & same ? b[p++] : -b[p++]; else if (!(q & same)) { v += b.readInt16BE(p); p += 2; } return v; }); };
    const X = co(2, 16), Y = co(4, 32), C = []; let s = 0; for (const e of ends) { C.push(X.slice(s, e + 1).map((x, i) => [x, Y[s + i], F[s + i] & 1])); s = e + 1; } return { adv, C }; };
  // cap height is measured on the flat top of a T
  const cap = Math.max(...glyph('T').C.flat().map(q => q[1]));
  return loaded[name] = { glyph, cap };
}
// One contour as many short straight pieces.
function flat(c, step) {
  const q = []; c.forEach((p, i) => { const n = c[(i + 1) % c.length]; q.push(p); if (!p[2] && !n[2]) q.push([(p[0] + n[0]) / 2, (p[1] + n[1]) / 2, 1]); });
  const s = q.findIndex(p => p[2]), r = [...q.slice(s), ...q.slice(0, s)], o = [], n = r.length;
  for (let i = 0; i < n;) { const a = r[i], b = r[(i + 1) % n]; if (b[2]) { for (let k = 0; k < step; k++) o.push([a[0] + (b[0] - a[0]) * k / step, a[1] + (b[1] - a[1]) * k / step]); i++; }
    else { const d = r[(i + 2) % n]; for (let k = 0; k < 8; k++) { const t = k / 8, u = 1 - t; o.push([0, 1].map(j => u * u * a[j] + 2 * u * t * b[j] + t * t * d[j])); } i += 2; } }
  return o;
}
export const poly2 = C => C.map(c => c.map((p, i) => (i ? 'L' : 'M') + f(p[0]) + ' ' + f(p[1])).join('') + 'Z').join('');
// A word with capitals 100 high, top at 0 and baseline at 100. warp(x, y, i) moves every point.
export function word(name, str, { track = 0, warp, kern = {} } = {}) {
  const F = open(name), k = 100 / F.cap; let x = 0;
  const L = [...str].map((l, i) => { const g = F.glyph(l); x += kern[i] || 0; const C = g.C.map(c => flat(c, warp ? 6 : 1).map(([a, b]) => { const p = [x + a * k, 100 - b * k]; return warp ? warp(p[0], p[1], i) : p; })), q = { l, x, C, d: poly2(C) }; const xs = C.flat().map(p => p[0]), ys = C.flat().map(p => p[1]); Object.assign(q, { x0: Math.min(...xs), x1: Math.max(...xs), y0: Math.min(...ys), y1: Math.max(...ys) }); x += g.adv * k + track; return q; });
  return { L, d: L.map(q => q.d).join(''), x0: Math.min(...L.map(q => q.x0)), x1: Math.max(...L.map(q => q.x1)), y0: Math.min(...L.map(q => q.y0)), y1: Math.max(...L.map(q => q.y1)) };
}
// A filter that lights a shape like a solid material. round: how soft the edge is, high: how far it stands up,
// grain: [size, strength] of the surface, shine: strength of the highlight, drop: [x, y, blur, strength] of its shadow.
export function lit({ round = 3, high = 5, grain, shine = .4, tight = 18, az = 235, el = 48, gain = 1.32, drop, seed = 3, tint = '#ffffff' }) {
  const i = id();
  return { u: `filter="url(#${i})"`, d: `<filter id="${i}" x="-25%" y="-25%" width="150%" height="160%" color-interpolation-filters="sRGB">` +
    `<feGaussianBlur in="SourceAlpha" stdDeviation="${round}" result="h0"/>` +
    (grain ? `<feTurbulence type="fractalNoise" baseFrequency="${grain[0]}" numOctaves="4" seed="${seed}" result="n0"/><feColorMatrix in="n0" values="0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0" result="n"/><feComposite in="h0" in2="n" operator="arithmetic" k1="${grain[1]}" k2="${f(1 - grain[1])}" result="h"/>` : `<feOffset in="h0" result="h"/>`) +
    `<feDiffuseLighting in="h" surfaceScale="${high}" diffuseConstant="1" lighting-color="${tint}" result="d"><feDistantLight azimuth="${az}" elevation="${el}"/></feDiffuseLighting>` +
    `<feComposite in="SourceGraphic" in2="d" operator="arithmetic" k1="${gain}" result="c"/>` +
    `<feSpecularLighting in="h" surfaceScale="${high}" specularConstant="${shine}" specularExponent="${tight}" lighting-color="#ffffff" result="s"><feDistantLight azimuth="${az}" elevation="${el + 8}"/></feSpecularLighting>` +
    `<feComposite in="c" in2="s" operator="arithmetic" k2="1" k3="1" result="l"/><feComposite in="l" in2="SourceAlpha" operator="in" result="o"/>` +
    (drop ? `<feGaussianBlur in="SourceAlpha" stdDeviation="${drop[2]}"/><feOffset dx="${drop[0]}" dy="${drop[1]}"/><feColorMatrix values="0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 ${drop[3]} 0" result="sh"/><feMerge><feMergeNode in="sh"/><feMergeNode in="o"/></feMerge>` : '') + '</filter>' };
}
export const blur = r => { const i = id(); return { d: `<filter id="${i}" x="-30%" y="-30%" width="160%" height="160%"><feGaussianBlur stdDeviation="${r}"/></filter>`, u: `filter="url(#${i})"` }; };
// Shakes an outline a little, for ink, burns and hand cut edges.
export const rough = (size, amt, seed = 2) => { const i = id(); return { d: `<filter id="${i}" x="-6%" y="-6%" width="112%" height="112%"><feTurbulence type="fractalNoise" baseFrequency="${size}" numOctaves="3" seed="${seed}"/><feDisplacementMap in="SourceGraphic" scale="${amt}" xChannelSelector="R" yChannelSelector="G"/></filter>`, u: `filter="url(#${i})"` }; };
