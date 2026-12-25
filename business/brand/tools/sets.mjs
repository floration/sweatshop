// Drawn letter sets for GGsoft. One recipe, many styles: W width, V upright thickness, H bar thickness, R and Ri outer and inner corners.
// cut: corners are straight cuts. ring: G and o are true circles. caps: SOFT. slab: feet on the F and T. slant: degrees.
import { poly, ringG, circle } from './shapes.mjs';

const f = n => +n.toFixed(3);
function cutPoly(pts, ox) {
  const out = [], n = pts.length;
  pts.forEach(([x, y, r = 0], i) => {
    const a = pts[(i + n - 1) % n], b = pts[(i + 1) % n], go = q => { const l = Math.hypot(q[0] - x, q[1] - y); return [x + (q[0] - x) * r / l, y + (q[1] - y) * r / l]; };
    for (const q of r ? [go(a), go(b)] : [[x, y]]) out.push(`${out.length ? 'L' : 'M'}${f(ox + q[0])} ${f(q[1])}`);
  });
  return out.join('') + 'Z';
}

export function letters({ W = 104, V = 27, H = 21, R = 30, Ri = 9, gap = 9, cut = false, ring = false, caps = false, slab = 0, slant = 0 } = {}) {
  const P = cut ? cutPoly : (p, x) => poly(p, x), q = W / 104, m0 = 50 - H / 2, m1 = 50 + H / 2, b = 100 - H, Rs = Math.min(R, m1 / 2);
  const Rg = Math.min(R, 33), sw = W * .9;
  const box = (x, y, w, h) => [[x, y], [x + w, y], [x + w, y + h], [x, y + h]];
  const L = {
    G: ring ? { w: 100, d: x => ringG(x + 50, 50, 50, 50 - V, 14, -3, H, 2) } : { w: W, d: x => { const t = 53 - H / 2, a = t - 10; return P([[0, 0, Rg], [W, 0, Rg], [W, a], [W - V, a], [W - V, H, Math.min(Ri, a - H - 1)], [V, H, Ri], [V, b, Ri],
      [W - V, b, Math.min(Ri, b - t - H - .5)], [W - V, t + H], [W / 2, t + H], [W / 2, t], [W, t], [W, 100, R], [0, 100, R]], x); } },
    s: { w: sw, d: x => P([[0, 0, Rs], [sw, 0], [sw, H], [V, H, 8], [V, m0, 8], [sw, m0, Rs], [sw, 100, Rs], [0, 100], [0, b], [sw - V, b, 8], [sw - V, m1, 8], [0, m1, Rs]], x) },
    o: ring ? { w: 100, d: x => circle(x + 50, 50, 50) + `M${x + V} 50A${50 - V} ${50 - V} 0 1 0 ${x + 100 - V} 50A${50 - V} ${50 - V} 0 1 0 ${x + V} 50Z` }
      : { w: W, d: x => P([[0, 0, R], [W, 0, R], [W, 100, R], [0, 100, R]], x) + P([[V, H, Ri], [V, b, Ri], [W - V, b, Ri], [W - V, H, Ri]], x) },
  };
  const u = 6, fs = u + V, t0 = fs + 46 * q, t1 = t0 + V, end = t1 + 33 * q;
  L.ft = { w: end, d: x => P([[u, 0, Rs], [fs + 28 * q, 0], [fs + 28 * q, H], [fs, H, 8], [fs, m0], [t0, m0], [t0, 0], [t1, 0], [t1, m0], [end, m0], [end, m1], [t1, m1], [t1, b, 8], [end, b], [end, 100],
    [t0, 100, Rs], [t0, m1], [fs, m1], [fs, 100], [u, 100], [u, m1], [-6, m1], [-6, m0], [u, m0]], x) };
  const fw = W * .82, tw = W * .92, g = slab, c = (tw - V) / 2;
  L.F = { w: fw + g, d: x => P([[0, 0], [fw + g, 0], [fw + g, H + g * 1.4], [fw + g - (g ? 14 : 0), H + g * 1.4], [fw + g - (g ? 14 : 0), H], [g + V, H], [g + V, m0], [fw - 8, m0], [fw - 8, m1], [g + V, m1],
    ...(g ? [[g + V, 100 - 16], [2 * g + V, 100 - 16], [2 * g + V, 100], [0, 100], [0, 84], [g, 84], [g, 16], [0, 16]] : [[V, 100], [0, 100]])], x) };
  L.T = { w: tw, d: x => P(g ? [[0, 0], [tw, 0], [tw, H + 14], [tw - 14, H + 14], [tw - 14, H], [c + V, H], [c + V, 84], [c + V + g, 84], [c + V + g, 100], [c - g, 100], [c - g, 84], [c, 84], [c, H], [14, H], [14, H + 14], [0, H + 14]]
    : [[0, 0], [tw, 0], [tw, H], [c + V, H], [c + V, 100], [c, 100], [c, H], [0, H]], x) };
  const k = Math.tan(slant * Math.PI / 180);
  // GG, soft or GGsoft as {b(color) drawing, w}
  return text => {
    let x = 0, d = '';
    const list = []; for (const t of text === 'soft' ? (caps ? ['s', 'o', 'F', 'T'] : ['s', 'o', 'ft']) : [...text]) { if (t === 'ft') x += 5; d += L[t].d(x); x += L[t].w + gap; }
    return { d, w: x - gap + 100 * k, sk: k, tf: k ? `transform="matrix(1 0 ${f(-k)} 1 ${f(100 * k)} 0)"` : '' };
  };
}
