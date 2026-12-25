// Geometry for the GGsoft marks. Everything is a filled outline: no strokes, no fonts.
const f = n => +n.toFixed(3);

// Polygon whose corners are rounded by the third number of each point.
export function poly(pts, ox = 0, oy = 0, s = 1) {
  const n = pts.length, out = [];
  for (let i = 0; i < n; i++) {
    const [px, py] = pts[(i + n - 1) % n], [x, y, r = 0] = pts[i], [nx, ny] = pts[(i + 1) % n];
    const X = v => f(ox + v * s), Y = v => f(oy + v * s);
    if (!r) { out.push(`${i ? 'L' : 'M'}${X(x)} ${Y(y)}`); continue; }
    const la = Math.hypot(px - x, py - y), lb = Math.hypot(nx - x, ny - y);
    const ax = (px - x) / la, ay = (py - y) / la, bx = (nx - x) / lb, by = (ny - y) / lb;
    const ang = Math.acos(Math.max(-1, Math.min(1, ax * bx + ay * by)));
    const d = r / Math.tan(ang / 2);
    const sweep = ax * by - ay * bx < 0 ? 1 : 0;
    out.push(`${i ? 'L' : 'M'}${X(x + ax * d)} ${Y(y + ay * d)}`);
    out.push(`A${f(r * s)} ${f(r * s)} 0 0 ${sweep} ${X(x + bx * d)} ${Y(y + by * d)}`);
  }
  return out.join('') + 'Z';
}

export const circle = (cx, cy, r) =>
  `M${f(cx - r)} ${f(cy)}A${f(r)} ${f(r)} 0 1 1 ${f(cx + r)} ${f(cy)}A${f(r)} ${f(r)} 0 1 1 ${f(cx - r)} ${f(cy)}Z`;

// Round G: ring R..r, the opening runs from y=-k down to the bar at y=bt, the bar is bh thick and starts at xb.
export function ringG(cx, cy, R, r, k, bt, bh, xb) {
  const at = (rad, y) => Math.sqrt(rad * rad - y * y);
  const P = (x, y) => `${f(cx + x)} ${f(cy + y)}`;
  return `M${P(at(R, k), -k)}A${f(R)} ${f(R)} 0 1 0 ${P(at(R, bt), bt)}L${P(xb, bt)}L${P(xb, bt + bh)}` +
    `L${P(at(r, bt + bh), bt + bh)}A${f(r)} ${f(r)} 0 1 1 ${P(at(r, k), -k)}Z`;
}

// Square-round letters, all 100 high so the word forms one solid block.
export const V = 27, H = 21, R = 30, Ri = 9;
export const LET = {
  G: { w: 104, d: [[[0, 0, R], [104, 0, R], [104, 34], [104 - V, 34], [104 - V, H, Ri], [V, H, Ri], [V, 100 - H, Ri],
    [104 - V, 100 - H, Ri], [104 - V, 64], [52, 64], [52, 44], [104, 44], [104, 100, R], [0, 100, R]]] },
  s: { w: 94, d: [[[0, 0, R], [94, 0], [94, H], [V, H, 8], [V, 39.5, 8], [94, 39.5, R], [94, 100, R], [0, 100], [0, 100 - H],
    [94 - V, 100 - H, 8], [94 - V, 60.5, 8], [0, 60.5, R]]] },
  o: { w: 104, d: [[[0, 0, R], [104, 0, R], [104, 100, R], [0, 100, R]],
    [[V, H, Ri], [V, 100 - H, Ri], [104 - V, 100 - H, Ri], [104 - V, H, Ri]]] },
  // f and t share one crossbar and are the same shape turned upside down
  ft: { w: 144, d: [[[8, 0, R], [64, 0], [64, H], [8 + V, H, 8], [8 + V, 39.5], [109 - V, 39.5], [109 - V, 0], [109, 0], [109, 39.5],
    [144, 39.5], [144, 60.5], [109, 60.5], [109, 100 - H, 8], [144, 100 - H], [144, 100], [109 - V, 100, R], [109 - V, 60.5],
    [8 + V, 60.5], [8 + V, 100], [8, 100], [8, 60.5], [-4, 60.5], [-4, 39.5], [8, 39.5]]] },
};

// The rest of the alphabet the product names need.
Object.assign(LET, {
  a: { w: 94, d: [[[0, 0, R], [94, 0, R], [94, 100], [67, 100], [67, 68], [V, 68], [V, 100], [0, 100]], [[V, H, Ri], [V, 47], [67, 47], [67, H, Ri]]] },
  c: { w: 94, d: [[[0, 0, R], [94, 0, R], [94, 34], [67, 34], [67, H, Ri], [V, H, Ri], [V, 79, Ri], [67, 79, Ri], [67, 66], [94, 66], [94, 100, R], [0, 100, R]]] },
  d: { w: 96, d: [[[0, 0], [96, 0, R], [96, 100, R], [0, 100]], [[V, H], [V, 79], [69, 79, Ri], [69, H, Ri]]] },
  e: { w: 86, d: [[[0, 0, R], [86, 0], [86, H], [V, H, 8], [V, 39.5], [80, 39.5], [80, 60.5], [V, 60.5], [V, 79, 8], [86, 79], [86, 100], [0, 100, R]]] },
  h: { w: 94, d: [[[0, 0], [V, 0], [V, 39.5], [67, 39.5], [67, 0], [94, 0], [94, 100], [67, 100], [67, 60.5], [V, 60.5], [V, 100], [0, 100]]] },
  i: { w: V, d: [[[0, 0], [V, 0], [V, 100], [0, 100]]] },
  k: { w: 95, d: [[[0, 0], [V, 0], [V, 39.5], [40, 39.5], [63, 0], [95, 0], [66, 50], [95, 100], [63, 100], [40, 60.5], [V, 60.5], [V, 100], [0, 100]]] },
  l: { w: 78, d: [[[0, 0], [V, 0], [V, 79, 8], [78, 79], [78, 100], [0, 100, R]]] },
  m: { w: 142, d: [[[0, 0], [142, 0, R], [142, 100], [115, 100], [115, H, Ri], [84.5, H], [84.5, 100], [57.5, 100], [57.5, H], [V, H], [V, 100], [0, 100]]] },
  n: { w: 94, d: [[[0, 0], [94, 0, R], [94, 100], [67, 100], [67, H, Ri], [V, H], [V, 100], [0, 100]]] },
  p: { w: 94, d: [[[0, 0], [94, 0, R], [94, 69, R], [V, 69], [V, 100], [0, 100]], [[V, H], [V, 48], [67, 48, Ri], [67, H, Ri]]] },
  r: { w: 94, d: [[[0, 0], [94, 0, R], [94, 52], [86, 59], [94, 66], [94, 100], [67, 100], [67, 69], [V, 69], [V, 100], [0, 100]], [[V, H], [V, 48], [67, 48, Ri], [67, H, Ri]]] },
  t: { w: 82, d: [[[0, 39.5], [20, 39.5], [20, 0], [47, 0], [47, 39.5], [82, 39.5], [82, 60.5], [47, 60.5], [47, 79, 8], [82, 79], [82, 100], [20, 100, R], [20, 60.5], [0, 60.5]]] },
  u: { w: 94, d: [[[0, 0], [V, 0], [V, 79, Ri], [67, 79, Ri], [67, 0], [94, 0], [94, 100, R], [0, 100, R]]] },
  v: { w: 98, d: [[[0, 0], [29, 0], [49, 68], [69, 0], [98, 0], [66, 100], [32, 100]]] },
  x: { w: 98, d: [[[0, 0], [32, 0], [49, 31], [66, 0], [98, 0], [68, 50], [98, 100], [66, 100], [49, 69], [32, 100], [0, 100], [30, 50]]] },
});

// The symbol: a hex nut and a round bolt, both a G, held together by one bar. One single outline, 86.6 x 100.
export function nut({ cx = 0, cy = 0, s = 1, hole = 33.5, R: Rb = 23.5, r = 10.5, k = 6.5, bt = 3.5, bh = 12, xb = 0, round = 7 } = {}) {
  const X = v => f(cx + v * s), Y = v => f(cy + v * s), e = 50 * Math.cos(Math.PI / 6);
  const at = (rad, y) => Math.sqrt(rad * rad - y * y), b2 = bt + bh;
  const arc = (rad, sweep, y) => `A${f(rad * s)} ${f(rad * s)} 0 1 ${sweep} ${X(at(rad, y))} ${Y(y)}`;
  const outer = poly([[e, -k], [e, -25, round], [0, -50, round], [-e, -25, round], [-e, 25, round], [0, 50, round], [e, 25, round], [e, bt]], cx, cy, s).slice(0, -1);
  return outer + `L${X(xb)} ${Y(bt)}L${X(xb)} ${Y(b2)}L${X(at(r, Math.min(b2, r)))} ${Y(Math.min(b2, r))}` + arc(r, 1, -k) +
    `L${X(at(Rb, -k))} ${Y(-k)}` + arc(Rb, 0, b2) + `L${X(at(hole, b2))} ${Y(b2)}` + arc(hole, 1, -k) + 'Z';
}

export function word(letters, gap = 9, ox = 0, oy = 0, s = 1) {
  let x = 0, d = '';
  for (const l of letters) {
    if (l === 'ft') x += 4;
    for (const p of LET[l].d) d += poly(p, ox + x * s, oy, s);
    x += LET[l].w + gap;
  }
  return { d, w: (x - gap) * s };
}
