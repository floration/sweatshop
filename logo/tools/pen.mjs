// Letters drawn from scratch the way they were made by hand: with a broad nib (textura, uncial),
// or as painted swelling capitals (lombard). A letter is a list of closed contours that are filled together.
import { f, arc, bez, vstroke, segs, dist } from './lib.mjs';

const area = c => c.reduce((s, p, i) => { const q = c[(i + 1) % c.length]; return s + p[0] * q[1] - q[0] * p[1]; }, 0);
const norm = c => area(c) < 0 ? [...c].reverse() : c;
const hull = pts => { const p = [...pts].sort((a, b) => a[0] - b[0] || a[1] - b[1]), x = (o, a, b) => (a[0] - o[0]) * (b[1] - o[1]) - (a[1] - o[1]) * (b[0] - o[0]), h = q => { const r = []; for (const v of q) { while (r.length > 1 && x(r.at(-2), r.at(-1), v) <= 0) r.pop(); r.push(v); } r.pop(); return r; }; return [...h(p), ...h(p.reverse())]; };
export const dOf = C => C.map(c => c.map((p, i) => (i ? 'L' : 'M') + f(p[0]) + ' ' + f(p[1])).join('') + 'Z').join('');
export const Q = (d, c, more = '') => `<path d="${d}" fill="${c}" ${more}/>`;
// The nib is a flat rectangle, w wide and h thick, held at ang degrees, dragged along each line.
export const nib = (lines, w = 22, ang = 40, h = 3) => lines.flatMap(l => { const a = ang * Math.PI / 180, u = [Math.cos(a) * w / 2, -Math.sin(a) * w / 2], v = [Math.sin(a) * h / 2, Math.cos(a) * h / 2], at = p => [[1, 1], [1, -1], [-1, 1], [-1, -1]].map(([s, t]) => [p[0] + s * u[0] + t * v[0], p[1] + s * u[1] + t * v[1]]);
  return l.slice(1).map((p, i) => norm(hull([...at(l[i]), ...at(p)]))); });
// A painted stroke whose width is w(t).
export const swell = (pts, w) => norm([...vstroke(pts, w).matchAll(/[ML](-?[\d.]+) (-?[\d.]+)/g)].map(m => [+m[1], +m[2]]));
const seg = (a, b, n = 14) => Array.from({ length: n + 1 }, (_, i) => [a[0] + (b[0] - a[0]) * i / n, a[1] + (b[1] - a[1]) * i / n]);
const ball = (x, y, r) => norm(arc(x, y, r, r, 0, 345, 23));

const textura = (w = 21) => ({
  G: [nib([[[74, 22], [54, 8], [18, 30], [18, 74], [44, 93], [76, 74], [76, 50], [60, 40], [46, 50]], [[42, 28], [42, 72]]], w), 94],
  S: [nib([[[66, 24], [46, 8], [18, 26], [18, 40], [62, 64], [62, 78], [36, 94], [10, 78]]], w), 80],
  o: [nib([[[14, 50], [14, 82], [32, 95]], [[14, 50], [32, 40], [50, 54], [50, 84], [32, 95]]], w), 66],
  f: [nib([[[20, 22], [20, 88], [27, 95]], [[20, 22], [38, 7], [51, 17]], [[4, 43], [42, 43]]], w), 50],
  t: [nib([[[20, 24], [20, 82], [34, 95], [48, 84]], [[4, 43], [44, 43]]], w), 56] });
const uncial = (w = 19) => ({
  G: [nib([arc(46, 50, 34, 42, -42, -322), [[44, 54], [80, 54]], bez([[76, 54], [76, 74], [76, 96], [66, 116]], 10)], w, 25), 96],
  S: [nib([bez([[66, 18], [56, 4], [16, 4], [16, 27], [16, 50], [66, 48], [66, 72], [66, 98], [22, 98], [10, 80]])], w, 25), 80],
  O: [nib([arc(46, 50, 34, 42, 0, 360, 60)], w, 25), 92],
  F: [nib([bez([[24, 10], [22, 40], [24, 80], [20, 118]], 10), bez([[22, 14], [36, 4], [50, 12], [66, 6]], 10), [[22, 52], [56, 50]]], w, 25), 70],
  T: [nib([bez([[4, 16], [20, 2], [50, 14], [74, 6]], 12), bez([[38, 12], [4, 50], [14, 92], [44, 92], [56, 92], [64, 86], [68, 78]])], w, 25), 78] });
const bell = (a, b, p = 1.3) => t => a + b * Math.pow(Math.max(0, Math.sin(Math.PI * t)), p), waist = (a, b, p = 3) => t => a + b * Math.pow(Math.abs(2 * t - 1), p), flare = (a, b, p = 2) => t => a + b * Math.pow(t, p);
const foot = x => swell(bez([[x - 21, 97], [x - 8, 91], [x + 8, 91], [x + 21, 97]], 12), waist(5, 5, 2));
const lombard = () => ({
  G: [[swell(arc(48, 50, 36, 45, -38, -325, 60), bell(4, 30)), swell(seg([77, 10], [77, 38]), waist(5, 13, 2)), swell(seg([77, 82], [78, 53]), flare(6, 15, 1.4)), swell(seg([88, 54], [50, 54]), flare(5, 12, 3))], 98],
  S: [[swell(bez([[68, 20], [58, 1], [15, 0], [15, 27], [15, 54], [70, 46], [70, 73], [70, 101], [20, 100], [11, 80]]), bell(4, 27, 1.5)), swell(seg([69, 5], [69, 33]), waist(5, 11, 2)), swell(seg([11, 68], [11, 96]), waist(5, 11, 2))], 84],
  O: [[swell(arc(47, 50, 32, 45, -86, -274, 40), bell(4, 28)), swell(arc(47, 50, 32, 45, -94, 94, 40), bell(4, 28))], 96],
  F: [[swell(seg([25, 5], [25, 95]), waist(17, 10)), foot(25), swell(seg([18, 7], [66, 7]), flare(6, 5)), swell(seg([65, 3], [65, 29]), t => 13 * (1 - t) + 1), swell(seg([25, 49], [54, 49]), flare(5, 19, 3))], 72],
  T: [[swell(seg([42, 5], [42, 95]), waist(17, 10)), foot(42), swell(seg([8, 7], [76, 7]), waist(6, 6)), swell(seg([8, 3], [8, 30]), t => 13 * (1 - t) + 1), swell(seg([76, 3], [76, 30]), t => 13 * (1 - t) + 1)], 84] });

// Same shape of result as word() in glyph.mjs. warp moves every point, skip leaves a gap for something drawn instead.
export function write(hand, str, { track = 0, kern = {}, warp = p => p, w, gap = {} } = {}) {
  const F = { textura, uncial, lombard }[hand](w); let x = 0;
  const L = [...str].map((l, i) => { x += kern[i] || 0; if (gap[i]) { const q = { l, x, C: [], d: '', x0: x, x1: x + gap[i], y0: 0, y1: 100 }; x += gap[i] + track; return q; }
    const C = F[l][0].map(c => c.map(p => warp([p[0] + x, p[1]], i))), a = C.flat(), xs = a.map(p => p[0]), ys = a.map(p => p[1]), q = { l, x, C, d: dOf(C), x0: Math.min(...xs), x1: Math.max(...xs), y0: Math.min(...ys), y1: Math.max(...ys) }; x += F[l][1] + track; return q; });
  const m = (k, fn) => fn(...L.map(q => q[k])); return { L, d: L.map(q => q.d).join(''), x0: m('x0', Math.min), x1: m('x1', Math.max), y0: m('y0', Math.min), y1: m('y1', Math.max) };
}
// Dots that follow the outside of letters at a distance, as in the island gospels.
export function halo(C, off, gap) {
  const S = segs(C.map(c => [...c, c[0]])), out = [];
  for (const c of C) c.forEach((p, i) => { const q = c[(i + 1) % c.length], l = Math.hypot(q[0] - p[0], q[1] - p[1]); if (l < .01) return; const n = [(q[1] - p[1]) / l, -(q[0] - p[0]) / l], N = Math.max(1, Math.ceil(l / 1.5));
    for (let k = 0; k <= N; k++) for (const a of k < N ? [0] : [0, .5, 1]) { let m = n; if (k === N) { const r = c[(i + 2) % c.length], l2 = Math.hypot(r[0] - q[0], r[1] - q[1]) || 1, n2 = [(r[1] - q[1]) / l2, -(r[0] - q[0]) / l2]; m = [n[0] * (1 - a) + n2[0] * a, n[1] * (1 - a) + n2[1] * a]; const h = Math.hypot(...m) || 1; m = [m[0] / h, m[1] / h]; }
      const t = k / N, x = p[0] + (q[0] - p[0]) * t + m[0] * off, y = p[1] + (q[1] - p[1]) * t + m[1] * off; if (dist(S, x, y) > off - .15 && out.every(o => Math.hypot(o[0] - x, o[1] - y) > gap)) out.push([x, y]); } });
  return out;
}
export const spiral = (x, y, r, a0, turns, dir = 1, n = 50) => Array.from({ length: n + 1 }, (_, i) => { const t = i / n, a = (a0 + dir * 360 * turns * t) * Math.PI / 180, k = r * Math.pow(1 - t, .85) + r * .06; return [x + k * Math.cos(a), y + k * Math.sin(a)]; });
export { ball, seg, bell, waist, flare };
