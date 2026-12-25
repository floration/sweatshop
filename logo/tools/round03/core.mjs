// Letters as center lines, and true parallel rails along them.
import { f, K } from '../lib.mjs';

// The line pts moved sideways by d. Corners get radius r at d = 0, more on the outside, less on the inside.
export function rail(pts, d = 0, closed = false, r = 0, x = 0, y = 0) {
  const n = pts.length, un = (a, b) => { const l = Math.hypot(b[0] - a[0], b[1] - a[1]); return [(b[0] - a[0]) / l, (b[1] - a[1]) / l]; };
  const S = (a, b) => `${f(x + a)} ${f(y + b)}`, V = i => {
    const p = pts[i], a = un(pts[(i + n - 1) % n], p), b = un(p, pts[(i + 1) % n]), n1 = [-a[1], a[0]], n2 = [-b[1], b[0]], k = d / (1 + n1[0] * n2[0] + n1[1] * n2[1]);
    const v = [p[0] + (n1[0] + n2[0]) * k, p[1] + (n1[1] + n2[1]) * k], c = a[0] * b[1] - a[1] * b[0], rr = (p[2] ?? r) ? Math.max(0, (p[2] ?? r) - d * Math.sign(c)) : 0, t = rr * Math.abs(c) / (1 + a[0] * b[0] + a[1] * b[1]);
    return { v, a, b, t, rr, sw: c > 0 ? 1 : 0 }; };
  const turn = q => `L${S(q.v[0] - q.a[0] * q.t, q.v[1] - q.a[1] * q.t)}` + (q.t ? `A${f(q.rr)} ${f(q.rr)} 0 0 ${q.sw} ${S(q.v[0] + q.b[0] * q.t, q.v[1] + q.b[1] * q.t)}` : '');
  if (closed) { const q = V(0); let o = `M${S(q.v[0] + q.b[0] * q.t, q.v[1] + q.b[1] * q.t)}`; for (let i = 1; i <= n; i++) o += turn(V(i % n)); return o + 'Z'; }
  const a = un(pts[0], pts[1]), z = un(pts[n - 2], pts[n - 1]); let o = `M${S(pts[0][0] - a[1] * d, pts[0][1] + a[0] * d)}`;
  for (let i = 1; i < n - 1; i++) o += turn(V(i));
  return o + `L${S(pts[n - 1][0] - z[1] * d, pts[n - 1][1] + z[0] * d)}`;
}
// Cuts the corners of a line at 45 degrees.
export const cham = (pts, c, closed) => pts.flatMap((p, i) => { const n = pts.length; if (!closed && (i === 0 || i === n - 1)) return [p]; const to = q => { const l = Math.hypot(q[0] - p[0], q[1] - p[1]), k = Math.min(c, l * .49); return [p[0] + (q[0] - p[0]) / l * k, p[1] + (q[1] - p[1]) / l * k]; }; return [to(pts[(i + n - 1) % n]), to(pts[(i + 1) % n])]; });

// Center lines of the letters, w wide, h high, stroke s. A positive offset is always the outside.
export const SK = {
  // the free height is split between the gap above the bar and the one below, so s must stay under a third of h
  G: (w, h, s) => { const top = s + (h - 3 * s) * .55, m = top + s / 2; return [[[[w, s / 2], [s / 2, s / 2], [s / 2, h - s / 2], [w - s / 2, h - s / 2], [w - s / 2, m], [w * .47, m]], false]]; },
  S: (w, h, s) => [[[[w, s / 2], [s / 2, s / 2], [s / 2, h / 2], [w - s / 2, h / 2], [w - s / 2, h - s / 2], [0, h - s / 2]], false]],
  O: (w, h, s) => [[[[s / 2, s / 2], [s / 2, h - s / 2], [w - s / 2, h - s / 2], [w - s / 2, s / 2]], true]],
  F: (w, h, s) => [[[[w, s / 2], [s / 2, s / 2], [s / 2, h]], false], [[[w * .87, h / 2], [s, h / 2]], false]],
  T: (w, h, s) => [[[[w, s / 2], [0, s / 2]], false], [[[w / 2, s], [w / 2, h]], false]],
};
// Lays out a word. o: h, s, gap, r, w (width per letter, or one number for all).
export function lay(word, o = {}) {
  const { h = 100, s = 25, gap = 8, r = 0 } = o, W = o.w ?? { G: 100, S: 92, O: 98, F: 86, T: 92 }; let x = 0;
  const L = [...word].map(l => { const w = typeof W === 'number' ? W : W[l], q = { l, x, w, P: SK[l](w, h, s) }; x += w + gap; return q; });
  return { L, w: x - gap, h, s, r };
}
// Path data of the letters i in pick, moved sideways by d.
export const path = (W, d = 0, pick = () => true, r = W.r) => W.L.filter((q, i) => pick(i, q.l)).map(q => q.P.map(([p, c]) => rail(p, d, c, r, q.x)).join('')).join('');
export const draw = (W, d, t, c, pick, r) => K(path(W, d, pick, r), c, f(t), 'stroke-miterlimit="8"');
export const solid = (W, c, pick, r) => draw(W, 0, W.s, c, pick, r);
// n rails of width t inside a stroke s: their offsets, outermost first.
export const offs = (n, s, t) => Array.from({ length: n }, (_, i) => s / 2 - t / 2 - i * (s - t) / (n - 1));
export const railed = (W, n, t, c, pick) => offs(n, W.s, t).map((d, i) => draw(W, d, t, Array.isArray(c) ? c[i] : c, pick)).join('');
// The same for any line.
export const strip = (pts, n, s, t, c, r = 0, closed = false) => offs(n, s, t).map((d, i) => K(rail(pts, d, closed, r), Array.isArray(c) ? c[i] : c, f(t), 'stroke-miterlimit="8"')).join('');
export const first2 = i => i < 2, rest = i => i > 1;
// Outline of the strokes of the letters in pick, to clip to.
export const area = (W, pick = () => true) => { const h = W.s / 2, o = []; W.L.forEach((q, i) => { if (!pick(i)) return; for (const [p, c] of q.P) { const m = p.length; for (let k = 0; k < (c ? m : m - 1); k++) { const a = p[k], b = p[(k + 1) % m], v = a[0] === b[0], e0 = !c && k === 0 ? 0 : h, e1 = !c && k === m - 2 ? 0 : h, s = Math.sign(v ? b[1] - a[1] : b[0] - a[0]), A = (v ? a[1] : a[0]) - s * e0, B = (v ? b[1] : b[0]) + s * e1, lo = Math.min(A, B), hi = Math.max(A, B); o.push(v ? `M${f(q.x + a[0] - h)} ${f(lo)}h${f(W.s)}V${f(hi)}h${f(-W.s)}z` : `M${f(q.x + lo)} ${f(a[1] - h)}H${f(q.x + hi)}v${f(W.s)}H${f(q.x + lo)}z`); } } }); return o.join(''); };
// Colors that mix: inks darken on paper, lights brighten on black.
export const ink = b => `<g style="mix-blend-mode:multiply">${b}</g>`, lamp = b => `<g style="mix-blend-mode:screen">${b}</g>`, iso = b => `<g style="isolation:isolate">${b}</g>`;
