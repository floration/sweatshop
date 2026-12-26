'use strict';
(async () => {
const $ = (id) => document.getElementById(id);
const esc = (s) => String(s).replace(/[&<>"]/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
// Arial for words, the browser's own monospace font for code. Titles are laid out as 32, everything else as 16.
const font = (px) => (px > 20 ? 'bold 27px' : '15px') + ' Arial, Helvetica, sans-serif';

// ---------- unpack ----------
const bin = Uint8Array.from(atob($('data').textContent.trim()), (c) => c.charCodeAt(0));
$('data').remove();
const D = JSON.parse(await new Response(new Blob([bin]).stream().pipeThrough(new DecompressionStream('gzip'))).text());
const MOD = 0, SUB = 1, UNIT = 2, FUNC = 3, TYPE = 4, DATA = 5, ASSET = 6;
const REPO = 'https://github.com/mikejsavage/cocainediesel/blob/' + D.commit + '/';
const COLORS = { client: '#ffcc26', cgame: '#ff64ff', renderer: '#00ffaa', shaders: '#64ff64', audio: '#b46bff', server: '#ff4b7d', game: '#ff8a2b', shared: '#28ccff', core: '#d6d6d6', platform: '#9a9aa8', tools: '#d3a468', assets: '#f0e2a0', libs: '#86a0b8' };
const N = D.n.map((r, i) => ({ i, k: r[0], p: r[1], n: r[2], x: r[3], y: r[4], w: r[5], h: r[6], head: r[7], d: r[8], f: r[9], a: r[10], b: r[11], e: r[12] || {}, kids: [], out: [], in: [] }));
for (const n of N) {
  if (n.p >= 0) N[n.p].kids.push(n.i);
  n.depth = n.p < 0 ? 0 : N[n.p].depth + 1;
  n.c = n.p < 0 ? COLORS[n.e.id] || '#fff' : N[n.p].c;
  n.id = n.e.id || (n.k === ASSET ? 'base/' + n.e.paths[0].replace(/(\/[^/.]+)\..*$/, '$1') : D.files[n.f][0] + ':' + n.n);
  n.lines = n.f >= 0 ? n.b - n.a + 1 + (n.e.more || []).reduce((s, m) => s + m[1] - m[0] + 1, 0) : 0;
}
const E = D.e;
E.forEach((e, i) => { N[e[0]].out.push(i); N[e[1]].in.push(i); });
// Vec3, Min2 and friends are used everywhere. Their wires would bury the map, so they only show on the helper itself.
const hub = N.map((n) => n.k >= FUNC && n.k <= DATA && n.in.length > 45);
const up = (i, depth) => { while (N[i].depth > depth) i = N[i].p; return i; };
const inside = (i, a) => { while (i >= 0) { if (i === a) return true; i = N[i].p; } return false; };
const ids = new Map(); for (const n of N) if (!ids.has(n.id)) ids.set(n.id, n.i);
const cvarsOf = new Map(), cmdsOf = new Map();
const push = (m, k, v) => { if (!m.has(k)) m.set(k, []); m.get(k).push(v); };
D.cvars.forEach((c) => push(cvarsOf, up(c[2], 2), c));
D.cmds.forEach((c) => push(cmdsOf, up(c[1], 2), c));
const fileLines = new Map();
const linesOf = (f) => { if (!fileLines.has(f)) fileLines.set(f, D.files[f][2].split('\n')); return fileLines.get(f); };
const codeOf = (n) => [[n.a, n.b], ...(n.e.more || [])].map(([a, b]) => linesOf(n.f).slice(a, b + 1).join('\n')).join('\n\n');

const world = N.filter((n) => n.p < 0).reduce((b, n) => ({ x0: Math.min(b.x0, n.x), y0: Math.min(b.y0, n.y), x1: Math.max(b.x1, n.x + n.w), y1: Math.max(b.y1, n.y + n.h) }), { x0: 1e9, y0: 1e9, x1: -1e9, y1: -1e9 });

// ---------- camera ----------
const cv = $('map'), g = cv.getContext('2d');
g.font = '100px monospace';
const CW = g.measureText('0').width / 100; // width of one code letter, for a 1px font
let W = 0, H = 0, dpr = 1;
const TOP = 58;
const cam = { x: 0, y: 0, s: 0.05 };
let fly = null, dirty = true, sel = -1, hover = -1, tour = null;
const calm = matchMedia('(prefers-reduced-motion: reduce)').matches;
// The side panel is as wide as its code needs, up to 60% of the window, or as wide as it was dragged.
let codeCols = 0, dragW = 0;
const side = () => {
  if (sel < 0 || innerWidth <= 760) return 0;
  const want = dragW || (codeCols ? Math.min(Math.ceil((codeCols + 7) * 14 * CW) + 66, innerWidth * 0.6) : 400);
  return Math.round(Math.max(Math.min(400, innerWidth * 0.6), Math.min(want, innerWidth - 240)));
};
const fitSide = () => document.documentElement.style.setProperty('--side', side() + 'px');
const foot = () => (sel >= 0 && innerWidth <= 760 && !tour ? innerHeight * 0.46 : 0) + (tour ? 170 : 0);
const minS = () => Math.min((W - 40) / (world.x1 - world.x0), (H - TOP - 60) / (world.y1 - world.y0)) * 0.7;
const MAXS = 26;
function resize() {
  dpr = window.devicePixelRatio || 1; W = innerWidth; H = innerHeight;
  cv.width = Math.round(W * dpr); cv.height = Math.round(H * dpr); dirty = true;
  fitSide();
}
function frameBox(x, y, w, h, fill = 0.86, cap = MAXS, bar = 38) {
  const top = TOP + bar, vw = W - side(), vh = H - top - foot();
  const s = Math.min(cap, Math.min(vw / w, vh / h) * fill);
  return { s, x: x + w / 2 - vw / 2 / s, y: y + h / 2 - (top + vh / 2) / s };
}
const homeView = () => frameBox(world.x0, world.y0, world.x1 - world.x0, world.y1 - world.y0, 0.94, MAXS, 0);
function viewOf(n, close) {
  if (n.k >= FUNC) return frameBox(n.x, n.y, n.w, n.h, close ? 0.97 : 0.62, close ? 12 : 7);
  const v = frameBox(n.x, n.y, n.w, n.h, 0.92);
  // On small screens, go in far enough that the box is properly open.
  const need = n.kids.length ? NEED[n.k] * 1.13 / n.head : 0;
  return v.s < need ? frameBox(n.x, n.y, n.w, n.h, 0.92 * need / v.s) : v;
}
function go(v, now) {
  if (now || calm) { Object.assign(cam, v); fly = null; dirty = true; return; }
  // Pull back far enough on the way to see both ends.
  const cx = (c) => c.x + W / 2 / c.s, cy = (c) => c.y + H / 2 / c.s;
  const from = { x: cx(cam), y: cy(cam), s: cam.s }, to = { x: cx(v), y: cy(v), s: v.s };
  const dist = Math.hypot(from.x - to.x, from.y - to.y);
  const mid = Math.min(from.s, to.s, Math.max(minS(), W * 0.55 / Math.max(1, dist)));
  fly = { from, to, mid, t0: performance.now(), ms: Math.min(1500, 450 + 170 * Math.abs(Math.log(from.s / mid)) + 170 * Math.abs(Math.log(to.s / mid))) };
}
function stepFly(now) {
  if (!fly) return;
  const t = Math.min(1, (now - fly.t0) / fly.ms), u = t * t * (3 - 2 * t);
  const la = Math.log(fly.from.s), lb = Math.log(fly.to.s), lm = Math.log(fly.mid);
  const dip = lm - Math.min(la, lb);
  const s = Math.exp(la + (lb - la) * u + dip * 4 * u * (1 - u));
  // Move across mostly while zoomed out.
  const v = u * u * (3 - 2 * u);
  const x = fly.from.x + (fly.to.x - fly.from.x) * v, y = fly.from.y + (fly.to.y - fly.from.y) * v;
  cam.s = s; cam.x = x - W / 2 / s; cam.y = y - H / 2 / s;
  if (t >= 1) fly = null;
  dirty = true;
}
function zoomAt(px, py, f) {
  fly = null;
  const s = Math.max(minS(), Math.min(MAXS, cam.s * f));
  cam.x += px / cam.s - px / s; cam.y += py / cam.s - py / s; cam.s = s; dirty = true;
}

// ---------- which boxes are open ----------
const NEED = [42, 30, 24];
const rep = new Int32Array(N.length), openA = new Float32Array(N.length);
let openKey = '', focusWires = [], focusKey = '';
const kindOn = [true, true, true, true, true, true, true];
function updateOpen() {
  let key = 0, count = 0;
  for (const n of N) {
    const po = n.p < 0 || openA[n.p] > 0;
    const px = n.head * cam.s;
    openA[n.i] = po && n.kids.length ? Math.max(0, Math.min(1, (px - NEED[n.k]) / (NEED[n.k] * 0.12))) : 0;
    if (openA[n.i] > 0) { count++; key = (key * 31 + n.i + 1) >>> 0; }
    rep[n.i] = po ? n.i : rep[n.p];
  }
  const k = count + ':' + key + ':' + kindOn.map(Number).join('');
  if (k !== openKey) { openKey = k; focusKey = ''; }
}
const HUBKINDS = (e) => e[2] !== 6 && hub[e[1]];
const linked = new Map();
function buildFocus(f) {
  const key = f + '|' + openKey;
  if (key === focusKey) return;
  focusKey = key; linked.clear(); focusWires = [];
  if (f < 0) return;
  const m = new Map();
  const visit = (i) => {
    for (const x of N[i].out) add(E[x], false);
    for (const x of N[i].in) add(E[x], true);
    N[i].kids.forEach(visit);
  };
  const add = (e, incoming) => {
    if (!kindOn[e[2]]) return;
    const o = incoming ? e[0] : e[1];
    if (inside(o, f) || (N[f].k < FUNC && HUBKINDS(e))) return;
    const r = rep[o];
    if (inside(f, r)) return;
    const k = r * 2 + (incoming ? 1 : 0);
    m.set(k, (m.get(k) || 0) + 1);
  };
  visit(f);
  focusWires = [...m].map(([k, v]) => [k >> 1, k & 1, v]).sort((a, b) => b[2] - a[2]).slice(0, 150);
  for (const [r, inc] of focusWires) linked.set(r, inc);
}

// ---------- text ----------
const widths = new Map();
function tw(s, px) { const k = px + s; let w = widths.get(k); if (w === undefined) { g.font = font(px); w = g.measureText(s).width; if (widths.size > 30000) widths.clear(); widths.set(k, w); } return w; }
function cut(s, px, max) {
  if (tw(s, px) <= max) return s;
  if (max < px * 1.6) return '';
  let a = 0, b = s.length;
  while (a < b) { const m = (a + b + 1) >> 1; if (tw(s.slice(0, m) + '..', px) <= max) a = m; else b = m - 1; }
  return a < 2 ? '' : s.slice(0, a) + '..';
}
const wraps = new Map();
function wrap(s, px, max) {
  const k = px + '|' + (max >> 3) + '|' + s;
  if (wraps.has(k)) return wraps.get(k);
  const out = []; let l = '';
  max = (max >> 3) << 3;
  for (const w of s.split(' ')) { const t = l ? l + ' ' + w : w; if (tw(t, px) > max && l) { out.push(l); l = w; } else l = t; }
  if (l) out.push(l);
  if (wraps.size > 4000) wraps.clear();
  wraps.set(k, out);
  return out;
}
const shade = (c, a) => { const v = parseInt(c.slice(1), 16); const f = (x, b) => Math.round(x * a + b * (1 - a)); return 'rgb(' + f(v >> 16, 26) + ',' + f((v >> 8) & 255, 26) + ',' + f(v & 255, 26) + ')'; };
for (const n of N) if (n.p < 0) n.sh = { tile: shade(n.c, 0.2), open: shade(n.c, 0.05), sub: shade(n.c, 0.1), unit: shade(n.c, 0.05), line: shade(n.c, 0.55), leaf: shade(n.c, 0.17), peek: shade(n.c, 0.72), dim: shade(n.c, 0.35) };
  else n.sh = N[n.p].sh;

// ---------- drawing ----------
// Who wrote it: still qfusion's code, or written by the CD devs since.
const QC = '#8fb4e8', DC = '#ffcc26';
let byOrigin = false;
const share = (o) => { const p = 100 * o[0] / (o[0] + o[1]); return o[0] === 0 ? 0 : o[1] === 0 ? 100 : p < 1 || p > 99 ? Math.max(0.1, Math.min(99.9, Math.round(p * 10) / 10)) : Math.round(p); };
const rest = (p) => Math.round((100 - p) * 10) / 10;
const originText = (o) => { const p = share(o); return p === 0 ? '100% CD' : p === 100 ? '100% qfusion' : p + '% qfusion, ' + rest(p) + '% CD'; };
// Most of the map is under a quarter qfusion, so the color scale is stretched at that end.
const originFill = (o, a) => { const t = o ? Math.sqrt(o[0] / (o[0] + o[1])) : 0, m = (x, y) => Math.round(((x * t + y * (1 - t)) * a) + 26 * (1 - a)); return o ? 'rgb(' + m(80, 255) + ',' + m(140, 204) + ',' + m(255, 38) + ')' : '#242424'; };
function originBar(o, x, y, w, h) { const q = w * o[0] / (o[0] + o[1]); g.fillStyle = QC; g.fillRect(x, y, q, h); g.fillStyle = DC; g.fillRect(x + q, y, w - q, h); }
// Claude's notes: one per box, with a verdict. Single asset files are covered by the note on their folder.
let byNote = false, only = -1, nextAt = -1;
const VERDICT = ['Fine', 'Good', 'Questionable', 'Problem'], VC = ['#8d97a8', '#4fd68a', '#ffcc26', '#ff5d5d'];
const noteOf = (n) => n.e.t || (n.k === ASSET ? N[n.p].e.t : null);
for (const n of N) n.v = [0, 0, 0, 0];
for (let i = N.length - 1; i >= 0; i--) { const n = N[i]; if (n.e.t) n.v[n.e.t[0]]++; if (n.p >= 0) n.v.forEach((c, k) => (N[n.p].v[k] += c)); }
const noteFill = (n, a) => { const t = noteOf(n), on = t && (only < 0 || (n.k < FUNC ? n.v[only] : t[0] === only)); return on ? shade(VC[only < 0 ? t[0] : only], a) : '#1d1d1d'; };
function noteBar(v, x, y, w, h) { const all = v[0] + v[1] + v[2] + v[3]; for (const k of [1, 0, 2, 3]) if (v[k]) { const q = w * v[k] / all; g.fillStyle = VC[k]; g.fillRect(x, y, q, h); x += q; } }
const labelsUp = [];
const KINDWORD = ['Module', 'Group', 'File', 'Function', 'Type', 'Data', 'Asset'];
const subtitle = (n) => n.k === UNIT ? (n.e.lib ? 'library' : n.e.asset ? n.kids.length + ' assets' : n.e.lines.toLocaleString('en-US') + ' lines') : '';
function drawNode(n, alpha) {
  const s = cam.s, x = (n.x - cam.x) * s, y = (n.y - cam.y) * s, w = n.w * s, h = n.h * s;
  if (x > W || y > H || x + w < 0 || y + h < 0 || w < 1.5) return;
  const o = openA[n.i], hot = n.i === sel || n.i === hover;
  g.globalAlpha = alpha;
  // Open boxes are the ground, then come the wires, then the closed boxes on top.
  if (!front) {
    if (o === 0) { tiles.push([n, alpha]); return; }
  }
  if (n.k >= FUNC) return drawLeaf(n, x, y, w, h, alpha, hot);
  if (front && o > 0) { drawTile(n, x, y, w, h, o, alpha); return; }
  g.fillStyle = o > 0 ? (n.k === MOD ? n.sh.open : n.k === SUB ? n.sh.sub : n.sh.unit) : byNote ? noteFill(n, 0.4) : byOrigin ? originFill(n.e.o, 0.42) : n.sh.tile;
  g.fillRect(x, y, w, h);
  if (byNote) { if (o === 0 && w > 30 && h > 24) noteBar(n.v, x, y + h - 5, w, 5); }
  else if (o === 0 && n.e.o && w > 30 && h > 24) originBar(n.e.o, x, y + h - 5, w, 5);
  if (n.k === MOD || (o === 0 && w > 30)) { g.fillStyle = n.c; g.fillRect(x, y, w, n.k === MOD ? Math.max(3, Math.min(6, w / 40)) : 2); }
  g.strokeStyle = hot || linked.has(n.i) ? (hot ? '#ffffff' : linked.get(n.i) ? '#28ccff' : '#ffcc26') : n.sh.line;
  g.lineWidth = hot ? 3 : linked.has(n.i) ? 2 : 1;
  g.strokeRect(x, y, w, h);
  if (o === 0) drawTile(n, x, y, w, h, o, alpha);
  else if (!front) {
    if (o < 1) tiles.push([n, alpha]);
    const ka = alpha * Math.max(0, (o - 0.3) / 0.7);
    if (ka > 0) for (const c of n.kids) drawNode(N[c], ka);
    const hh = n.head * s, px = hh > 46 && n.k !== UNIT ? 32 : 16;
    labelsUp.push([n, x, y, w, h, hh, px, alpha * o]);
  }
  g.globalAlpha = 1;
}
let front = false;
const tiles = [];
function drawTile(n, x, y, w, h, o, alpha) {
  if (o < 0.3 && w > 34) {
    g.globalAlpha = alpha * (1 - o / 0.3);
    let big = n.k !== UNIT ? w > 120 : w > 210;
    if (big && tw(n.n, 32) > w - 20) big = false;
    const px = big ? 32 : 16, t = cut(n.n, px, w - 12);
    let ty = y + 8;
    if (h > px + 8 && t) { g.font = font(px); g.fillStyle = byOrigin || byNote ? '#fff' : n.c; g.textBaseline = 'top'; g.fillText(t, Math.round(x + (big ? 10 : 7)), Math.round(ty)); ty += px + 6; }
    const words = byNote && n.e.t ? n.e.t[1] : n.d;
    if (words && w > 110) {
      g.font = font(16); g.fillStyle = '#e6e6e6';
      const L = wrap(words, 16, w - 22), room = Math.floor((y + h - ty - (n.e.o && !byNote ? 28 : 8)) / 18);
      for (let i = 0; i < Math.min(L.length, room); i++) g.fillText(i === room - 1 && L.length > room ? L[i].replace(/.{0,3}$/, '') + '..' : L[i], Math.round(x + (big ? 10 : 7)), Math.round(ty + i * 18));
      ty += Math.min(L.length, Math.max(0, room)) * 18 + 4;
      if (byNote) { g.globalAlpha = 1; return; }
      const lines = subtitle(n), org = n.e.o ? originText(n.e.o) : '', both = lines && org ? lines + ', ' + org : lines || org;
      const st = tw(both, 16) < w - 20 ? both : cut(org || lines, 16, w - 14);
      const base = y + h - (st ? 32 : 6);
      if (st && ty + 18 < y + h) { g.fillStyle = byOrigin ? '#fff' : '#c4c4c4'; g.fillText(st, Math.round(x + (big ? 10 : 7)), Math.round(y + h - 26)); }
      // What is in the box, as far as there is room.
      if (n.kids.length && base - ty > 24) {
        if (!n.peek) n.peek = n.kids.map((c) => N[c].n).join(', ');
        const P = wrap(n.peek, 16, w - 22), fit = Math.floor((base - ty - 4) / 18);
        g.fillStyle = byOrigin ? '#d8d8d8' : n.sh.peek;
        for (let i = 0; i < Math.min(P.length, fit); i++) g.fillText(i === fit - 1 && P.length > fit ? P[i].replace(/,?$/, '') + ' ..' : P[i], Math.round(x + (big ? 10 : 7)), Math.round(ty + 4 + i * 18));
      }
    }
  }
  g.globalAlpha = 1;
}
const untab = (l) => { let o = ''; for (const c of l) o += c === '\t' ? ' '.repeat(4 - o.length % 4) : c; return o; };
const longest = (L) => L.reduce((m, l) => Math.max(m, l.length), 0);
function layCode(n) {
  if (n.cl) return n.cl;
  const L = codeOf(n).split('\n').map((l) => untab(l).trimEnd());
  const Wd = n.w - 12, Hd = n.h - 24;
  const widest = Math.max(12, Math.min(120, longest(L) + 1));
  const cw = CW * 0.9;
  let best = null;
  for (let c = 1; c < 14; c++) { const per = Math.ceil(L.length / c), lh = Math.min(9, Hd / per, Wd / c / (widest * cw)); if (!best || lh > best.lh * 1.02) best = { c, per, lh, col: Wd / c }; }
  return (n.cl = Object.assign(best, { L }));
}
function drawLeaf(n, x, y, w, h, alpha, hot) {
  const s = cam.s;
  g.fillStyle = byNote ? noteFill(n, 0.3) : byOrigin ? originFill(n.e.o, 0.3) : n.k === FUNC ? n.sh.leaf : '#1a1a1a';
  g.fillRect(x, y, w, h);
  if (w < 14) return;
  if (!byNote && n.e.o && h > 14) originBar(n.e.o, x, y + h - 3, w, 3);
  const lk = linked.has(n.i);
  g.strokeStyle = hot ? '#fff' : lk ? (linked.get(n.i) ? '#28ccff' : '#ffcc26') : n.sh.dim;
  g.lineWidth = hot || lk ? 2 : 1;
  if (n.k === TYPE) g.setLineDash([6, 3]); else if (n.k === DATA) g.setLineDash([2, 3]);
  g.strokeRect(x, y, w, h);
  g.setLineDash([]);
  if (w < 44 || h < 18) return;
  const px = 20 * s > 40 && tw(n.n, 32) < w - 16 ? 32 : 16;
  g.font = font(px); g.textBaseline = 'top';
  const t = cut(n.n, px, w - 10);
  if (t) { g.fillStyle = hot ? '#fff' : n.k === FUNC ? '#f2f2f2' : n.c; g.fillText(t, Math.round(x + 6), Math.round(y + Math.min(4 * s, 8))); }
  if (byNote && n.e.t) {
    // The note takes the place of the code, as far as there is room.
    const top = Math.round(y + Math.min(4 * s, 8)) + px + 6, L = w > 90 ? wrap(n.e.t[1], 16, w - 16) : [], room = Math.floor((y + h - top - 2) / 18);
    if (room < 1) return;
    g.font = font(16); g.fillStyle = '#e6e6e6';
    for (let i = 0; i < Math.min(L.length, room); i++) g.fillText(cut(i === room - 1 && L.length > room ? L[i].replace(/.{0,3}$/, '') + '..' : L[i], 16, w - 10), Math.round(x + 6), top + i * 18);
    return;
  }
  if (n.k === ASSET) { if (h > 40) { g.fillStyle = '#a9a9a9'; g.font = font(16); g.fillText(cut(n.e.ext + '  ' + bytes(n.e.size), 16, w - 10), Math.round(x + 6), Math.round(y + 26)); } return; }
  if (s < 1.2) { if (h > 44 && w > 90) { g.fillStyle = '#a9a9a9'; g.font = font(16); const ln = n.lines + (n.lines === 1 ? ' line' : ' lines'), pc = n.e.o ? share(n.e.o) + '% qfusion' : ln; g.fillText(tw(ln + ', ' + pc, 16) < w - 10 && n.e.o ? ln + ', ' + pc : cut(pc, 16, w - 10) === pc ? pc : cut(ln, 16, w - 10), Math.round(x + 6), Math.round(y + 25)); } return; }
  const c = layCode(n), lh = c.lh * s, y0 = y + 22 * s;
  const fade = Math.max(0, Math.min(1, (s - 1.2) / 0.5));
  g.globalAlpha = alpha * fade;
  if (lh < 3.2) {
    g.fillStyle = '#6f6f6f';
    for (let i = 0; i < c.L.length; i += lh < 1.4 ? 2 : 1) {
      const l = c.L[i]; if (!l) continue;
      const ind = l.length - l.trimStart().length;
      g.fillRect(x + (6 + Math.floor(i / c.per) * c.col + ind * c.lh * CW * 0.9) * s, y0 + (i % c.per) * lh, Math.min(c.col * s * 0.95, (l.length - ind) * lh * CW * 0.9), Math.max(0.6, lh * 0.5));
    }
  } else {
    g.save(); g.beginPath(); g.rect(x, y, w, h); g.clip();
    g.font = (lh * 0.9).toFixed(2) + 'px monospace';
    for (let i = 0; i < c.L.length; i++) {
      const l = c.L[i], ly = y0 + (i % c.per) * lh;
      if (!l || ly < TOP - lh || ly > H) continue;
      const lx = x + (6 + Math.floor(i / c.per) * c.col) * s;
      if (lx > W || lx + c.col * s < 0) continue;
      g.fillStyle = /^\s*(\/\/|\*|\/\*|--|#)/.test(l) ? '#8c8c8c' : '#d6d6d6';
      const ind = l.length - l.trimStart().length;
      g.fillText(l.trimStart(), lx + ind * lh * CW * 0.9, ly, Math.max(1, c.col * s - ind * lh * CW * 0.9 - 2 * s));
    }
    g.restore();
  }
}
const bytes = (b) => (b > 1048576 ? (b / 1048576).toFixed(1) + ' MB' : b > 1024 ? Math.round(b / 1024) + ' KB' : b + ' bytes');
function wire(a, b, arrow) {
  const s = cam.s, A = [(a.x + a.w / 2 - cam.x) * s, (a.y + a.h / 2 - cam.y) * s], B = [(b.x + b.w / 2 - cam.x) * s, (b.y + b.h / 2 - cam.y) * s];
  const dx = B[0] - A[0], dy = B[1] - A[1], cx = (A[0] + B[0]) / 2 - dy * 0.13, cy = (A[1] + B[1]) / 2 + dx * 0.13;
  // Walk the curve out of both boxes and keep the part in between.
  const at = (t) => [(1 - t) * (1 - t) * A[0] + 2 * t * (1 - t) * cx + t * t * B[0], (1 - t) * (1 - t) * A[1] + 2 * t * (1 - t) * cy + t * t * B[1]];
  const out = (n, C, dir) => {
    let lo = 0, hi = 1;
    for (let k = 0; k < 11; k++) { const t = (lo + hi) / 2, P = at(dir > 0 ? t : 1 - t); if (Math.abs(P[0] - C[0]) < n.w * s / 2 + 2 && Math.abs(P[1] - C[1]) < n.h * s / 2 + 2) lo = t; else hi = t; }
    return hi;
  };
  const t0 = out(a, A, 1), t1 = 1 - out(b, B, -1);
  if (t1 <= t0) return false;
  const p = at(t0), q = at(t1);
  const mix = (i, C) => (1 - t0) * (1 - t1) * A[i] + (t0 * (1 - t1) + t1 * (1 - t0)) * C + t0 * t1 * B[i];
  const mx = mix(0, cx), my = mix(1, cy);
  if (Math.max(p[0], q[0], mx) < 0 || Math.min(p[0], q[0], mx) > W || Math.max(p[1], q[1], my) < 0 || Math.min(p[1], q[1], my) > H) return false;
  g.beginPath(); g.moveTo(p[0], p[1]); g.quadraticCurveTo(mx, my, q[0], q[1]); g.stroke();
  if (arrow) {
    const t = Math.atan2(q[1] - my, q[0] - mx), z = 6 + g.lineWidth * 1.5;
    g.beginPath(); g.moveTo(q[0], q[1]); g.lineTo(q[0] - z * Math.cos(t - 0.45), q[1] - z * Math.sin(t - 0.45)); g.lineTo(q[0] - z * Math.cos(t + 0.45), q[1] - z * Math.sin(t + 0.45)); g.fillStyle = g.strokeStyle; g.fill();
  }
  return true;
}
let drawn = 0;
// Wires belong to the box under the mouse and nothing else. A finger cannot hover, so there it is the tapped box.
let touch = matchMedia('(hover: none)').matches && innerWidth <= 760, mouse = null;
const wired = () => (hover >= 0 && !openA[hover] ? hover : touch ? sel : -1);
function draw(now) {
  drawn++;
  g.setTransform(dpr, 0, 0, dpr, 0, 0);
  g.globalAlpha = 1; g.fillStyle = '#161616'; g.fillRect(0, 0, W, H);
  updateOpen();
  const f = wired();
  buildFocus(f);
  labelsUp.length = tiles.length = 0;
  front = false;
  for (const n of N) if (n.p < 0) drawNode(n, 1);
  if (f >= 0) {
    const mv = calm || shot ? 0 : (now / 40) % 18;
    for (let i = focusWires.length - 1; i >= 0; i--) {
      const [r, inc, v] = focusWires[i];
      g.globalAlpha = 0.9; g.strokeStyle = inc ? '#28ccff' : '#ffcc26'; g.lineWidth = Math.min(6, 1.5 + Math.log2(v) * 0.6);
      g.setLineDash([12, 6]); g.lineDashOffset = -mv;
      if (inc) wire(N[r], N[f], true); else wire(N[f], N[r], true);
    }
    g.setLineDash([]);
  }
  front = true;
  for (const [n, a] of tiles) drawNode(n, a);
  // Names of open boxes, on top of the wires.
  g.textBaseline = 'top';
  for (const [n, x, y, w, h, hh, px, a] of labelsUp) {
    const depthTop = TOP + 44;
    const lx = Math.max(x + 10, 12), stick = Math.max(y + Math.min(hh * 0.22, 14), depthTop);
    if (stick + px > y + hh + 2) continue; // scrolled past the header, the breadcrumbs take over from here
    const room = Math.min(x + w, W - side()) - lx - 8;
    const t = cut(n.n, px, room);
    if (!t || stick + px > y + h) continue;
    g.globalAlpha = a; g.font = font(px); g.fillStyle = n.c; g.fillText(t, Math.round(lx), Math.round(stick));
    const tx = lx + tw(t, px) + 14;
    if (n.d && x + w - tx > 160) { g.font = font(16); g.fillStyle = '#b5b5b5'; g.fillText(cut(n.d, 16, Math.min(x + w, W - side()) - tx - 8), Math.round(tx), Math.round(stick + (px - 16) / 2)); }
  }
  g.globalAlpha = 1;
  // No need for a small map while the big one is all in view.
  const all = cam.s <= homeView().s * 1.15;
  if (mini.hidden !== all) mini.hidden = all;
  if (!all) drawMini();
}

// ---------- minimap ----------
const mini = $('mini'), mg = mini.getContext('2d');
const MW = 220, MH = 140;
const ms = Math.min((MW - 12) / (world.x1 - world.x0), (MH - 12) / (world.y1 - world.y0));
const mx0 = (MW - (world.x1 - world.x0) * ms) / 2 - world.x0 * ms, my0 = (MH - (world.y1 - world.y0) * ms) / 2 - world.y0 * ms;
function drawMini() {
  const r = Math.max(1, Math.round(dpr)); if (mini.width !== MW * r) { mini.width = MW * r; mini.height = MH * r; mini.style.width = MW + 'px'; }
  mg.setTransform(r, 0, 0, r, 0, 0); mg.clearRect(0, 0, MW, MH);
  for (const n of N) if (n.k <= SUB) { mg.fillStyle = n.k === MOD ? n.sh.tile : n.sh.line; mg.fillRect(mx0 + n.x * ms, my0 + n.y * ms, Math.max(1, n.w * ms), Math.max(1, n.h * ms)); }
  mg.strokeStyle = '#fff'; mg.lineWidth = 1.5;
  const w = Math.max(5, W / cam.s * ms), h = Math.max(4, H / cam.s * ms);
  mg.strokeRect(mx0 + (cam.x + W / 2 / cam.s) * ms - w / 2, my0 + (cam.y + H / 2 / cam.s) * ms - h / 2, w, h);
}
function miniGo(e) {
  const b = mini.getBoundingClientRect();
  fly = null; cam.x = (e.clientX - b.left - mx0) / ms - W / 2 / cam.s; cam.y = (e.clientY - b.top - my0) / ms - H / 2 / cam.s; dirty = true;
}
mini.addEventListener('pointerdown', (e) => { mini.setPointerCapture(e.pointerId); miniGo(e); });
mini.addEventListener('pointermove', (e) => { if (e.buttons) miniGo(e); });

// ---------- picking ----------
function pick(px, py) {
  const x = cam.x + px / cam.s, y = cam.y + py / cam.s;
  let hit = -1, list = N.filter((n) => n.p < 0).map((n) => n.i);
  for (;;) {
    const i = list.find((k) => { const n = N[k]; return x >= n.x && y >= n.y && x <= n.x + n.w && y <= n.y + n.h; });
    if (i === undefined) return hit;
    hit = i;
    if (!(openA[i] > 0.5)) return hit;
    list = N[i].kids;
  }
}

// ---------- breadcrumbs, panel ----------
let crumbKey = '';
function crumbs() {
  const px = (W - side()) / 2, py = TOP + (H - TOP - foot()) / 2;
  let i = pick(px, py);
  while (i >= 0 && !(openA[i] > 0.5)) i = N[i].p;
  if (i + '' === crumbKey) return;
  crumbKey = i + '';
  const path = [];
  for (let k = i; k >= 0; k = N[k].p) path.unshift(k);
  $('crumbs').innerHTML = path.map((k) => '<button data-go="' + k + '" style="--c:' + N[k].c + '">' + esc(N[k].n) + '</button>').join('');
}
const chain = (i) => { const a = []; for (let k = N[i].p; k >= 0; k = N[k].p) a.unshift(N[k].n); return a.join(' / '); };
const item = (i, note) => '<li><button data-go="' + i + '" style="--c:' + N[i].c + '"><span>' + esc(N[i].n) + '</span><em>' + esc(note) + '</em></button></li>';
function relations(n) {
  // Containers list what they connect to at their own level.
  const res = [new Map(), new Map()];
  const visit = (i) => {
    N[i].out.forEach((x) => add(0, E[x], E[x][1])); N[i].in.forEach((x) => add(1, E[x], E[x][0])); N[i].kids.forEach(visit);
  };
  const add = (d, e, o) => {
    if (inside(o, n.i)) return;
    if (n.k < FUNC) { if (d === 0 && HUBKINDS(e)) return; o = up(o, n.depth); }
    const r = res[d].get(o) || { c: 0, kinds: new Set(), label: '' };
    r.c++; r.kinds.add(e[2]); if (e[4]) r.label = D.labels[e[4]];
    res[d].set(o, r);
  };
  visit(n.i);
  return res.map((m) => [...m].sort((a, b) => b[1].c - a[1].c || N[a[0]].k - N[b[0]].k || (N[a[0]].n < N[b[0]].n ? -1 : 1)));
}
const VERB = [['calls', 'passes along', 'uses type', 'uses data', 'includes', 'loads', 'links to'], ['calls it', 'passes it along', 'uses it', 'uses it', 'includes it', 'loads it', 'links here']];
const KEYWORDS = new Set('if else for while do switch case default break continue return struct enum class union const static constexpr inline template typename using void bool int float char auto true false NULL nullptr sizeof new delete this extern local function end then nil and or not in out inout cbuffer register discard uint float2 float3 float4 float3x3 float4x4 u8 u16 u32 u64 s8 s16 s32 s64 size_t'.split(' '));
function codeHtml(n) {
  const go = new Map();
  for (const x of n.out) { const t = E[x][1]; if (N[t].k !== UNIT) go.set(N[t].n.split('::').pop(), t); }
  const src = codeOf(n).split('\n').map((l) => untab(l).trimEnd()), all = ownersOf(n.f);
  codeCols = longest(src);
  const html = src.join('\n').replace(/(\/\/[^\n]*|\/\*[\s\S]*?\*\/|--[^\n]*)|("(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*')|\b(\d[\w.]*)|([A-Za-z_]\w*)|[&<>]/g, (m, c, s, num, id) => {
    if (c) return c.startsWith('--') && !D.files[n.f][0].endsWith('.lua') ? esc(m) : m.split('\n').map((l) => '<span class="t-c">' + esc(l) + '</span>').join('\n');
    if (s) return '<span class="t-s">' + esc(m) + '</span>';
    if (num) return '<span class="t-n">' + m + '</span>';
    if (id) return go.has(id) ? '<a href="#' + esc(encodeURI(N[go.get(id)].id)) + '" data-go="' + go.get(id) + '">' + id + '</a>' : KEYWORDS.has(id) ? '<span class="t-k">' + id + '</span>' : id;
    return esc(m);
  }).split('\n');
  // Every line knows its number and who wrote it. Lines too long for the panel wrap to just past their own indent.
  const at = [[n.a, n.b], ...(n.e.more || [])].flatMap(([a, b], i) => [...(i ? [-1] : []), ...Array.from({ length: b - a + 1 }, (_, k) => a + k)]);
  return html.map((l, i) => {
    const o = all[at[i]], ind = src[i].length - src[i].trimStart().length + 4;
    return '<div class="ln' + (o === 'q' ? ' q' : o === 'c' ? ' c' : '') + '"' + (at[i] >= 0 ? ' data-l="' + (at[i] + 1) + '"' : '') + ' style="--i:' + ind + 'ch">' + (l || '<br>') + '</div>';
  }).join('');
}
const owners = new Map();
function ownersOf(f) {
  if (!owners.has(f)) owners.set(f, [...(D.files[f][3] || '').matchAll(/([qc])(\d+)/g)].map((m) => m[1].repeat(+m[2])).join(''));
  return owners.get(f);
}
const srcPath = (f) => (D.files[f][0].endsWith('.lua') ? 'base/' : 'source/') + D.files[f][0];
// The boxes with one verdict: listV is the list open in the panel, trail the list a box was reached from.
let listV = -1, trail = null;
const countText = (c, v) => c.toLocaleString('en-US') + ' ' + VERDICT[v].toLowerCase() + (v === 3 && c !== 1 ? 's' : '');
function noted(root, v) {
  const res = [], visit = (i) => { if (N[i].e.t && N[i].e.t[0] === v) res.push(i); N[i].kids.forEach(visit); };
  visit(root);
  return res;
}
function notedHtml(root, v) {
  // One heading per file. A note on a whole file or group goes under its own name.
  let h = '', last = -1;
  for (const i of noted(root, v)) {
    const n = N[i], box = n.k >= FUNC ? n.p : i;
    if (box !== last) {
      const path = []; for (let k = box; k >= 0 && k !== root; k = N[k].p) path.unshift(N[k].n);
      h += (last < 0 ? '' : '</ul>') + '<h2>' + esc(path.join(' / ') || N[root].n) + '</h2><ul class="noted">'; last = box;
    }
    h += '<li><button data-go="' + i + '" data-listed style="--c:' + VC[v] + '"><b>' + esc(n.n) + '</b><em>' + (n.k === UNIT && n.e.lib ? 'library' : n.k === UNIT && n.e.asset ? 'folder' : KINDWORD[n.k].toLowerCase()) + '</em><span>' + esc(n.e.t[1]) + '</span></button></li>';
  }
  return h + '</ul>';
}
function openList(v, at) {
  listV = v; panel();
  const b = at === undefined ? null : $('panel').querySelector('[data-listed][data-go="' + at + '"]');
  if (b) { b.classList.add('was'); b.scrollIntoView({ block: 'center' }); }
}
function panel() {
  const el = $('panel');
  document.body.classList.toggle('side', sel >= 0);
  codeCols = 0;
  if (sel < 0) { el.hidden = true; fitSide(); return; }
  const n = N[sel], [out, inn] = relations(n);
  const kindWord = n.k === UNIT ? (n.e.lib ? 'Library' : n.e.asset ? 'Folder' : 'File') : n.k === TYPE && n.e.sub ? n.e.sub[0].toUpperCase() + n.e.sub.slice(1) : KINDWORD[n.k];
  let h = '<button class="close" data-close aria-label="Close">X</button>';
  if (trail) {
    const all = noted(trail.root, trail.v), at = all.indexOf(sel);
    h += '<div class="trail"><button data-back>Back to the list</button>' + (at + 1 < all.length ? '<button data-go="' + all[at + 1] + '" data-listed>Next</button>' : '') + '<span>' + (at + 1) + ' of ' + countText(all.length, trail.v) + '</span></div>';
  }
  h += '<div class="kind">' + kindWord + (n.p >= 0 ? ' in ' + esc(chain(sel)) : '') + '</div>';
  h += '<h1' + (n.n.length > 20 ? ' class="long"' : '') + ' style="--c:' + n.c + '">' + esc(n.n) + '</h1>';
  if (n.d) h += '<p>' + esc(n.d) + '</p>';
  const note = noteOf(n);
  if (note) h += '<div class="note" style="--v:' + VC[note[0]] + '"><b>' + VERDICT[note[0]] + '</b> <span>' + (n.e.t ? 'Claude\'s note' : 'Claude\'s note on the folder') + '</span><p>' + esc(note[1]) + '</p></div>';
  if (n.kids.length) h += '<div class="counts">' + [3, 2, 1, 0].filter((k) => n.v[k]).map((k) => '<button data-list="' + k + '" aria-pressed="' + (k === listV) + '" title="' + (k === listV ? 'Close the list' : 'List them') + '"><i class="dot" style="background:' + VC[k] + '"></i>' + countText(n.v[k], k) + '</button>').join('') + '</div>';
  if (listV >= 0) { fitSide(); el.innerHTML = h + notedHtml(sel, listV); el.hidden = false; el.scrollTop = 0; return; }
  if (n.f >= 0) h += '<p class="where"><a target="_blank" rel="noopener" href="' + REPO + srcPath(n.f) + '#L' + (n.a + 1) + '-L' + (n.b + 1) + '">' + esc(D.files[n.f][0]) + ', line ' + (n.a + 1) + '</a></p>';
  if (n.e.files) h += '<p class="where">' + n.e.files.map((f) => '<a target="_blank" rel="noopener" href="' + REPO + srcPath(f) + '">' + esc(D.files[f][0]) + '</a> ' + D.files[f][1].toLocaleString('en-US') + ' lines').join('<br>') + '</p>';
  if (n.k === ASSET) h += '<p class="where">' + n.e.paths.map((p) => 'base/' + esc(p)).join('<br>') + '<br>' + bytes(n.e.size) + '</p>';
  if (n.e.o) {
    const [q, c] = n.e.o, p = share(n.e.o);
    h += '<div class="org"><i style="flex:' + q + '"></i><i style="flex:' + c + '"></i></div><p class="orgt"><span>' + p + '% still qfusion</span><span>' + rest(p) + '% by CD devs</span></p><p class="where">' + q.toLocaleString('en-US') + ' and ' + c.toLocaleString('en-US') + ' lines of code</p>';
  } else if (n.e.lib) h += '<p class="where">Not counted as either: this is outside code.</p>';
  if (n.kids.length || n.k >= FUNC) h += '<p><button data-fly="' + n.i + '">Zoom to it</button></p>';
  if (n.k >= FUNC && n.f >= 0) h += '<h2>Code</h2><pre>' + codeHtml(n) + '</pre>';
  const list = (rows, d) => {
    const li = rows.map(([o, r]) => item(o, n.k >= FUNC && r.label ? r.label : (n.k < FUNC ? r.c + (r.c === 1 ? ' wire' : ' wires') : [...r.kinds].map((k) => VERB[d][k])[0])));
    return '<ul>' + li.slice(0, 14).join('') + '</ul>' + (li.length > 14 ? '<ul hidden>' + li.slice(14).join('') + '</ul><button data-more>Show ' + (li.length - 14) + ' more</button>' : '');
  };
  if (out.length) h += '<h2>Uses ' + out.length + '</h2>' + list(out, 0);
  if (inn.length) h += '<h2 class="in">Used by ' + inn.length + '</h2>' + list(inn, 1);
  if (n.k >= FUNC && !inn.length && n.k !== ASSET) h += '<p class="where">Nothing I could find uses this. It may be called through a table or a macro.</p>';
  const cm = cmdsOf.get(sel), cr = cvarsOf.get(sel);
  if (cm) h += '<h2>Console commands</h2><ul>' + cm.map((c) => item(c[1], '').replace('<span>' + esc(N[c[1]].n), '<span>' + esc(c[0])).replace('<em></em>', '<em>' + esc(N[c[1]].n) + '</em>')).join('') + '</ul>';
  if (cr) h += '<h2>Settings</h2><ul>' + cr.map((c) => '<li class="set">' + esc(c[0]) + ' <span>default ' + (c[1] === '' ? 'empty' : esc(c[1])) + '</span></li>').join('') + '</ul>';
  if (n.kids.length) {
    h += '<h2>Inside</h2>';
    const li = n.kids.map((k) => item(k, N[k].k >= FUNC ? (N[k].k === ASSET ? N[k].e.ext : KINDWORD[N[k].k].toLowerCase()) : ''));
    h += '<ul>' + li.slice(0, 30).join('') + '</ul>' + (li.length > 30 ? '<ul hidden>' + li.slice(30).join('') + '</ul><button data-more>Show ' + (li.length - 30) + ' more</button>' : '');
  }
  fitSide();
  el.innerHTML = h; el.hidden = false; el.scrollTop = 0;
}
// Drag the panel's edge to size it, double click the edge to let it size itself again.
const grip = $('grip');
grip.addEventListener('pointerdown', (e) => { if (e.isTrusted) grip.setPointerCapture(e.pointerId); e.preventDefault(); });
grip.addEventListener('pointermove', (e) => { if (e.buttons) { dragW = innerWidth - e.clientX; fitSide(); dirty = true; crumbKey = ''; } });
grip.addEventListener('dblclick', () => { dragW = 0; fitSide(); dirty = true; crumbKey = ''; });
function select(i, move, now) {
  sel = i; hover = -1; focusKey = ''; listV = -1;
  if (trail && !(i >= 0 && inside(i, trail.root) && N[i].e.t && N[i].e.t[0] === trail.v)) trail = null;
  panel(); dirty = true; crumbKey = '';
  if (move && i >= 0) go(viewOf(N[i]), now);
  if (!shot) history.replaceState(null, '', i >= 0 ? '#' + encodeURI(N[i].id) : location.pathname + location.search);
}
document.addEventListener('click', (e) => {
  const t = e.target.closest('[data-go],[data-fly],[data-close],[data-more],[data-list],[data-back]');
  if (!t) return;
  if (t.dataset.go !== undefined) {
    if (e.ctrlKey || e.metaKey) return;
    e.preventDefault();
    if (t.dataset.listed !== undefined && listV >= 0) trail = { root: sel, v: listV };
    select(+t.dataset.go, true);
  }
  else if (t.dataset.list !== undefined) { trail = null; openList(+t.dataset.list === listV ? -1 : +t.dataset.list); }
  else if (t.dataset.back !== undefined) { const { root, v } = trail, at = sel; trail = null; select(root, false); openList(v, at); }
  else if (t.dataset.fly !== undefined) go(viewOf(N[+t.dataset.fly], true));
  else if (t.dataset.close !== undefined) select(-1);
  else { t.previousElementSibling.hidden = false; t.remove(); }
});

// ---------- mouse, touch, keys ----------
const ptr = new Map(); let moved = 0, pinch = 0;
// What is under the mouse, also when the map moved and the mouse did not.
function point() { if (!mouse || fly || ptr.size) return; const h = pick(...mouse); if (h !== hover) { hover = h; dirty = true; cv.classList.toggle('over', h >= 0 && !openA[h]); } }
cv.addEventListener('pointerdown', (e) => { touch = e.pointerType === 'touch'; if (e.isTrusted) cv.setPointerCapture(e.pointerId); ptr.set(e.pointerId, [e.clientX, e.clientY]); moved = ptr.size > 1 ? 99 : 0; fly = null; pinch = 0; popups(); });
cv.addEventListener('pointermove', (e) => {
  const p = ptr.get(e.pointerId);
  if (e.pointerType !== 'touch') { mouse = [e.clientX, e.clientY]; touch = false; }
  if (!p) { point(); return; }
  const dx = e.clientX - p[0], dy = e.clientY - p[1];
  p[0] = e.clientX; p[1] = e.clientY;
  if (ptr.size === 1) { moved += Math.abs(dx) + Math.abs(dy); if (moved > 5) { cam.x -= dx / cam.s; cam.y -= dy / cam.s; dirty = true; cv.classList.add('drag'); } }
  else {
    const [a, b] = [...ptr.values()], d = Math.hypot(a[0] - b[0], a[1] - b[1]);
    cam.x -= dx / 2 / cam.s; cam.y -= dy / 2 / cam.s;
    if (pinch) zoomAt((a[0] + b[0]) / 2, (a[1] + b[1]) / 2, d / pinch);
    pinch = d; dirty = true;
  }
});
let lastTap = 0, lastHit = -1;
const lift = (e) => {
  if (!ptr.delete(e.pointerId)) return;
  pinch = 0; cv.classList.remove('drag');
  if (e.type === 'pointercancel' || moved > 5 || ptr.size) return;
  const h = pick(e.clientX, e.clientY), now = performance.now();
  if (now - lastTap < 380 && h === lastHit && h >= 0) { select(h, true); lastTap = 0; return; }
  lastTap = now; lastHit = h;
  select(h, false);
};
cv.addEventListener('pointerup', lift); cv.addEventListener('pointercancel', lift);
cv.addEventListener('pointerleave', () => { mouse = null; if (hover >= 0) { hover = -1; dirty = true; } });
cv.addEventListener('wheel', (e) => { e.preventDefault(); const d = e.deltaMode ? e.deltaY * 30 : e.deltaY; zoomAt(e.clientX, e.clientY, Math.exp(-Math.max(-240, Math.min(240, d)) * (e.ctrlKey ? 0.01 : 0.0022))); }, { passive: false });
const mid = () => [(W - side()) / 2, (H + TOP) / 2];
$('zin').onclick = () => zoomAt(...mid(), 1.6);
$('zout').onclick = () => zoomAt(...mid(), 1 / 1.6);
$('home').onclick = () => { endTour(); select(-1); go(homeView()); };
addEventListener('keydown', (e) => {
  if (e.target.tagName === 'INPUT') return;
  const step = 120 / cam.s;
  const K = { ArrowLeft: () => (cam.x -= step), ArrowRight: () => (cam.x += step), ArrowUp: () => (cam.y -= step), ArrowDown: () => (cam.y += step), '+': () => zoomAt(...mid(), 1.4), '=': () => zoomAt(...mid(), 1.4), '-': () => zoomAt(...mid(), 1 / 1.4), '/': () => $('q').focus(), Escape: () => { popups(); if (tour) endTour(); else select(-1); } };
  if (K[e.key] && !e.ctrlKey && !e.metaKey && !(e.key.startsWith('Arrow') && e.target.closest('#panel'))) { e.preventDefault(); if (e.key !== 'Escape') fly = null; K[e.key](); dirty = true; }
});

// ---------- search ----------
const index = N.map((n) => ({ t: n.n, l: n.n.toLowerCase(), i: n.i, w: n.e.asset ? 'Folder' : n.e.lib ? 'Library' : KINDWORD[n.k], r: n.k <= UNIT ? 0 : n.k === FUNC ? 1 : 2 }))
  .concat(D.cvars.map((c) => ({ t: c[0], l: c[0].toLowerCase(), i: c[2], w: 'Setting', r: 0.5 })), D.cmds.map((c) => ({ t: c[0], l: c[0].toLowerCase(), i: c[1], w: 'Command', r: 0.5 })));
function search(q) {
  q = q.trim().toLowerCase();
  if (!q) return [];
  const res = [];
  for (const x of index) { const p = x.l.indexOf(q); if (p < 0) continue; res.push([(x.l === q ? 0 : p === 0 ? 10 : /[_\W]/.test(x.l[p - 1]) ? 20 : 30) + x.r + x.l.length / 100, x]); }
  if (res.length < 8 && q.length > 3) for (const n of N) if (n.k <= UNIT && n.d.toLowerCase().includes(q) && !res.some((r) => r[1].i === n.i)) res.push([50, { t: n.n, i: n.i, w: KINDWORD[n.k] }]);
  return res.sort((a, b) => a[0] - b[0]).slice(0, 40).map((r) => r[1]);
}
let hits = [], hitAt = 0;
function showHits() {
  const el = $('hits');
  if (!$('q').value.trim()) { el.hidden = true; return; }
  el.innerHTML = hits.map((x, i) => '<li data-hit="' + i + '"' + (i === hitAt ? ' class="on"' : '') + '>' + esc(x.t) + '<span>' + x.w + ' in ' + esc(chain(x.i) || 'the map') + '</span></li>').join('') || '<li class="none">Nothing called that</li>';
  el.hidden = false;
  const on = el.querySelector('.on'); if (on) on.scrollIntoView({ block: 'nearest' });
}
const takeHit = (i) => { if (!hits[i]) return; endTour(); $('hits').hidden = true; $('q').blur(); select(hits[i].i, true); };
$('q').addEventListener('input', () => { hits = search($('q').value); hitAt = 0; showHits(); });
$('q').addEventListener('focus', () => { popups(); if ($('q').value) { hits = search($('q').value); showHits(); } });
$('q').addEventListener('keydown', (e) => {
  if (e.key === 'ArrowDown' || e.key === 'ArrowUp') { e.preventDefault(); hitAt = Math.max(0, Math.min(hits.length - 1, hitAt + (e.key === 'ArrowDown' ? 1 : -1))); showHits(); }
  else if (e.key === 'Enter') takeHit(hitAt);
  else if (e.key === 'Escape') { $('hits').hidden = true; $('q').blur(); }
});
$('hits').addEventListener('pointerdown', (e) => { const li = e.target.closest('[data-hit]'); if (li) { e.preventDefault(); takeHit(+li.dataset.hit); } });
$('q').addEventListener('blur', () => { $('hits').hidden = true; });

// ---------- tours, wire filters ----------
function popups(open) {
  for (const [b, p] of [['tourbtn', 'tours'], ['wirebtn', 'wires']]) { const on = p === open && $(p).hidden; $(p).hidden = !on; $(b).setAttribute('aria-expanded', on); }
}
$('orgall').textContent = 'Whole game: ' + (() => { const o = N.filter((n) => n.p < 0 && n.e.o).reduce((s, n) => [s[0] + n.e.o[0], s[1] + n.e.o[1]], [0, 0]), p = Math.round(1000 * o[0] / (o[0] + o[1])) / 10; return p + '% qfusion, ' + rest(p) + '% CD'; })();
function views(org, note) {
  byOrigin = org; byNote = note; only = nextAt = -1;
  $('orgbtn').setAttribute('aria-pressed', org); $('orgkey').hidden = !org;
  $('notebtn').setAttribute('aria-pressed', note); $('notekey').hidden = !note;
  noteKey(); dirty = true;
}
const totals = N.reduce((s, n) => (n.p < 0 ? s.map((c, k) => c + n.v[k]) : s), [0, 0, 0, 0]);
function noteKey() {
  $('notekey').innerHTML = [3, 2, 1, 0].map((k) => '<button data-v="' + k + '" aria-pressed="' + (only === k) + '"><i class="dot" style="background:' + VC[k] + '"></i>' + VERDICT[k] + '<em>' + totals[k].toLocaleString('en-US') + '</em></button>').join('') + (only < 0 ? '' : '<button data-v="next">Go to the next one</button>');
}
$('notekey').onclick = (e) => {
  const b = e.target.closest('[data-v]'); if (!b) return;
  if (b.dataset.v === 'next') {
    for (let k = 0; k < N.length; k++) { nextAt = (nextAt + 1) % N.length; const t = N[nextAt].e.t; if (t && t[0] === only) { endTour(); select(nextAt, true); return; } }
    return;
  }
  only = only === +b.dataset.v ? -1 : +b.dataset.v; nextAt = -1; noteKey(); dirty = true;
};
$('orgbtn').onclick = () => views(!byOrigin, false);
$('notebtn').onclick = () => views(false, !byNote);
$('tourbtn').onclick = () => popups('tours');
$('wirebtn').onclick = () => popups('wires');
$('tours').innerHTML = D.tours.map((t, i) => '<button class="row" data-tour="' + i + '">' + esc(t.title) + '<span>' + esc(t.text) + '</span></button>').join('');
$('tours').onclick = (e) => { const b = e.target.closest('[data-tour]'); if (b) { popups(); startTour(+b.dataset.tour); } };
const WIRES = ['Function calls', 'Functions passed around', 'Types used', 'Data used', 'Libraries and includes', 'Assets loaded', 'Network and tables'];
$('wires').innerHTML = WIRES.map((w, i) => '<label><input type="checkbox" checked data-kind="' + i + '">' + w + '</label>').join('') +
  '<p><i class="key" style="color:#ffcc26"></i> what the box uses</p><p><i class="key" style="color:#28ccff"></i> what uses the box</p><p>Point at a box to see its wires, or tap it on a phone. Zoomed out, one wire stands for many connections and thicker means more.</p><p>Source: Cocaine Diesel, GPL v2, commit ' + esc(D.commit.slice(0, 7)) + '. ' + D.stats.files + ' files, ' + D.stats.lines.toLocaleString('en-US') + ' lines, ' + D.stats.funcs.toLocaleString('en-US') + ' functions, ' + D.stats.edges.toLocaleString('en-US') + ' connections.</p>';
$('wires').onchange = (e) => { kindOn[+e.target.dataset.kind] = e.target.checked; focusKey = ''; dirty = true; };
function startTour(i) { tour = { i, at: 0 }; document.body.classList.add('touring'); stepTour(); }
function endTour() { tour = null; $('tour').hidden = true; document.body.classList.remove('touring'); }
function stepTour(now) {
  const t = D.tours[tour.i], [node, text] = t.steps[tour.at], last = tour.at === t.steps.length - 1;
  $('tour').innerHTML = '<div class="n">' + esc(t.title) + ', stop ' + (tour.at + 1) + ' of ' + t.steps.length + '</div><p>' + esc(text) + '</p><div class="bar">' + (tour.at ? '<button data-t="-1">Back</button>' : '') + '<button class="go" data-t="1">' + (last ? 'Finish' : 'Next') + '</button><button data-t="0">Leave tour</button></div>';
  $('tour').hidden = false;
  select(node, true, now);
}
$('tour').onclick = (e) => {
  const b = e.target.closest('[data-t]'); if (!b) return;
  const d = +b.dataset.t, len = D.tours[tour.i].steps.length;
  if (!d) return endTour();
  if (tour.at + d >= len) { endTour(); select(-1); go(homeView()); return; }
  tour.at += d; stepTour();
};

// ---------- go ----------
let shot = null;
const hash = () => { try { return decodeURI(location.hash.slice(1)); } catch (e) { return ''; } };
addEventListener('resize', () => { const home = Math.abs(cam.s - homeView().s) < 1e-4; resize(); if (home && sel < 0) go(homeView(), true); });
addEventListener('hashchange', () => { const i = ids.get(hash()); if (i !== undefined && i !== sel) select(i, true); });
resize();
go(homeView(), true);
$('load').remove();
const h0 = hash();
if (h0.startsWith('shot=')) {
  shot = new URLSearchParams(h0);
  const i = ids.get(shot.get('shot'));
  if (shot.get('tour')) { tour = { i: +shot.get('tour'), at: +shot.get('at') || 0 }; document.body.classList.add('touring'); stepTour(true); }
  else if (i !== undefined) { if (shot.get('sel')) select(i, true, true); else go(viewOf(N[i]), true); }
  if (shot.get('z')) zoomAt(...mid(), +shot.get('z'));
  if (shot.get('q')) { $('q').value = shot.get('q'); hits = search(shot.get('q')); showHits(); }
  if (shot.get('hov')) { draw(0); hover = ids.get(shot.get('hov')); }
  if (shot.get('org')) $('orgbtn').click();
  if (shot.get('notes')) $('notebtn').click();
  if (shot.get('only')) $('notekey').querySelector('[data-v="' + shot.get('only') + '"]').click();
  if (shot.get('list')) $('panel').querySelector('[data-list="' + shot.get('list') + '"]').click();
  if (shot.get('pick')) { $('panel').querySelectorAll('.noted [data-go]')[+shot.get('pick')].click(); go(viewOf(N[sel]), true); }
  if (shot.get('pop')) popups(shot.get('pop'));
} else if (ids.has(h0)) select(ids.get(h0), true, true);

if (h0 === 'selftest') {
  shot = new URLSearchParams();
  const out = [], bad = [];
  const ok = (c, s) => { if (!c) bad.push(s); };
  try {
    ok(N.length > 3500, 'too few nodes'); ok(E.length > 8000, 'too few wires');
    for (const [q, want] of [['pmove', 'Pmove'], ['w_fire_bullet', 'W_Fire_Bullet'], ['vulkan', 'vulkan_backend'], ['deagle', 'deagle'], ['cg_drawhud', 'CG_DrawHUD'], ['sv_hostname', 'sv_hostname']]) ok(search(q).some((r) => r.t === want), 'search ' + q);
    const has = (a, b) => N.some((n) => n.n === a && n.out.some((x) => N[E[x][1]].n === b));
    for (const [a, b] of [['G_Damage', 'G_Killed'], ['Qcommon_Frame', 'SV_Frame'], ['Qcommon_Frame', 'CL_Frame'], ['ClientThink', 'Pmove'], ['CG_PredictMovement', 'Pmove'], ['CL_GameModule_RenderView', 'CG_RenderView'], ['CG_RenderView', 'DrawEntities'], ['GT_CallPlayerKilled', 'Bomb_PlayerKilled']]) ok(has(a, b), a + ' should reach ' + b);
    const views = [homeView(), ...N.filter((n) => n.k <= SUB || n.i % 23 === 0).flatMap((n) => [viewOf(n), viewOf(n, true)])];
    for (const v of views) { go(v, true); draw(0); }
    for (const n of N) if (n.k < FUNC || n.i % 29 === 0) { go(viewOf(n), true); draw(0); const c = pick((n.x + 3 - cam.x) * cam.s, (n.y + 3 - cam.y) * cam.s); ok(c === n.i || inside(c, n.i) || (N[c] && inside(n.i, c)), 'pick ' + n.id); select(n.i, false); draw(0); }
    for (let t = 0; t < D.tours.length; t++) { startTour(t); for (let k = 0; k < D.tours[t].steps.length; k++) { tour.at = k; stepTour(true); draw(0); ok(sel === D.tours[t].steps[k][0] && !$('panel').hidden, 'tour ' + t); } endTour(); }
    go(homeView(), true); select(N.find((n) => n.n === 'Pmove').i, true, true); draw(0); ok(focusWires.length === 0, 'wires without pointing');
    hover = sel; draw(0); ok(focusWires.length > 5, 'Pmove shows no wires');
    hover = -1; touch = true; draw(0); ok(focusWires.length > 5, 'no wires for a tapped box'); touch = false; draw(0); ok(focusWires.length === 0, 'wires stay');
    // Code always fits the panel and every line has its number.
    for (const n of N) if (n.k >= FUNC && n.f >= 0 && n.i % 17 === 0) { select(n.i, false); const p = $('panel').querySelector('pre'); ok(p.scrollWidth <= p.clientWidth && $('panel').scrollWidth <= $('panel').clientWidth, 'code too wide: ' + n.id); ok(p.children.length === codeOf(n).split('\n').length && p.lastChild.dataset.l === String((n.e.more ? n.e.more[n.e.more.length - 1][1] : n.b) + 1), 'lines of ' + n.id); }
    // Work the page the way a person would: click, drag, scroll, search, tour, links in code.
    select(-1); go(homeView(), true); draw(0);
    const srv = N.find((n) => n.n === 'Server'), sx = (srv.x + srv.w / 2 - cam.x) * cam.s, sy = (srv.y + srv.h / 2 - cam.y) * cam.s;
    const ev = (t, x, y) => cv.dispatchEvent(new PointerEvent(t, { clientX: x, clientY: y, pointerId: 5, pointerType: 'mouse', bubbles: true }));
    ev('pointermove', sx, sy); ok(hover === srv.i, 'hover');
    ev('pointerdown', sx, sy); ev('pointerup', sx, sy); ok(sel === srv.i, 'click to pick');
    const ox = cam.x; ev('pointerdown', sx, sy); ev('pointermove', sx + 80, sy); ev('pointerup', sx + 80, sy); ok(cam.x < ox && sel === srv.i, 'drag');
    const os = cam.s; cv.dispatchEvent(new WheelEvent('wheel', { deltaY: -100, clientX: sx, clientY: sy, cancelable: true })); ok(cam.s > os, 'wheel zoom');
    $('q').value = 'g_damage'; $('q').dispatchEvent(new Event('input')); $('q').dispatchEvent(new KeyboardEvent('keydown', { key: 'Enter' }));
    ok(N[sel].n === 'G_Damage', 'search and enter');
    const link = [...$('panel').querySelectorAll('pre [data-go]')].find((b) => b.textContent === 'G_Killed'); ok(link, 'links in code'); link.click(); ok(N[sel].n === 'G_Killed', 'following a link in code');
    if (fly) { stepFly(fly.t0 + fly.ms / 2); ok(cam.s > 0 && isFinite(cam.x), 'flight'); stepFly(fly.t0 + 1e5); ok(!fly && Math.abs(cam.s - viewOf(N[sel]).s) < 1e-6, 'landing'); }
    for (const n of N) if (n.kids.length && n.k < UNIT) { const s = n.kids.reduce((a, c) => a + (N[c].e.o ? N[c].e.o[0] + N[c].e.o[1] : 0), 0); ok(s === (n.e.o ? n.e.o[0] + n.e.o[1] : 0), 'origin counts of ' + n.n); }
    ok($('panel').querySelector('.org') && $('panel').querySelector('.ln.q, .ln.c'), 'origin in the panel');
    $('orgbtn').click(); draw(0); ok(byOrigin && !$('orgkey').hidden, 'origin view'); $('orgbtn').click(); ok(!byOrigin, 'origin view off');
    // Every box has a note, the panel shows it and the notes view can step through a verdict.
    const bare = N.filter((n) => !noteOf(n)); ok(!bare.length, bare.length + ' boxes without a note, first ' + (bare[0] || {}).id);
    ok($('panel').querySelector('.note p').textContent === N[sel].e.t[1], 'note in the panel');
    $('orgbtn').click(); $('notebtn').click(); ok(byNote && !byOrigin && !$('notekey').hidden && $('orgkey').hidden, 'notes view');
    for (const v of [homeView(), ...N.filter((n) => n.k <= SUB || n.i % 41 === 0).map((n) => viewOf(n))]) { go(v, true); draw(0); }
    $('notekey').querySelector('[data-v="3"]').click(); draw(0); ok(only === 3, 'only problems');
    const was = sel; $('notekey').querySelector('[data-v="next"]').click(); ok(sel !== was && N[sel].e.t[0] === 3, 'next problem'); if (fly) stepFly(fly.t0 + 1e5); draw(0);
    // The counts in the panel open a list, the list leads to the box, and there is a way back.
    const P = (q) => $('panel').querySelector(q);
    for (const n of N) if (n.kids.length && (n.k <= SUB || n.i % 19 === 0)) for (let v = 0; v < 4; v++) if (n.v[v]) {
      select(n.i, false); P('[data-list="' + v + '"]').click();
      const L = [...$('panel').querySelectorAll('.noted [data-go]')];
      ok(L.length === n.v[v] && L.every((b) => N[b.dataset.go].e.t[0] === v && inside(+b.dataset.go, n.i)), 'list ' + v + ' of ' + n.id);
      ok($('panel').scrollWidth <= $('panel').clientWidth, 'list too wide: ' + n.id);
    }
    const gm = N.find((n) => n.k === MOD && n.e.id === 'game'); select(gm.i, false); P('[data-list="3"]').click();
    const L3 = noted(gm.i, 3); $('panel').querySelectorAll('.noted [data-go]')[1].click(); ok(sel === L3[1] && P('[data-back]') && listV < 0, 'going to a listed box');
    if (fly) stepFly(fly.t0 + 1e5); ok(Math.abs(cam.s - viewOf(N[sel]).s) < 1e-6, 'arriving at a listed box');
    P('.trail [data-go]').click(); ok(sel === L3[2], 'next in the list');
    P('[data-back]').click(); ok(sel === gm.i && listV === 3 && P('.was').dataset.go === String(L3[2]), 'back to the list');
    P('[data-list="3"]').click(); ok(listV < 0 && !P('.noted'), 'closing the list');
    P('[data-list="3"]').click(); P('.noted [data-go]').click(); select(srv.i, false); ok(!trail && !P('.trail'), 'leaving the list');
    $('notebtn').click(); ok(!byNote && only === -1 && $('notekey').hidden, 'notes view off');
    $('tourbtn').click(); ok(!$('tours').hidden, 'tour list'); $('tours').querySelector('[data-tour="2"]').click(); ok(tour && N[sel].n === 'KeyEvent', 'tour start');
    $('tour').querySelector('[data-t="1"]').click(); ok(tour.at === 1, 'tour next'); $('tour').querySelector('[data-t="0"]').click(); ok(!tour, 'leaving a tour');
    $('panel').querySelector('[data-close]').click(); ok(sel < 0 && $('panel').hidden, 'closing the panel');
    go(viewOf(N.find((n) => n.n === 'Pmove')), true); hover = N.find((n) => n.n === 'Pmove').i; draw(0);
    const wn = focusWires.length; $('wires').querySelector('[data-kind="0"]').click(); draw(0); ok(focusWires.length < wn, 'wire filter'); $('wires').querySelector('[data-kind="0"]').click();
    out.push(N.length + ' boxes, ' + E.length + ' wires, ' + drawn + ' pictures drawn');
  } catch (e) { bad.push(e.stack || String(e)); }
  const pre = document.createElement('pre'); pre.id = 'selftest'; pre.textContent = (bad.length ? 'FAIL ' + bad.slice(0, 12).join(' | ') : 'PASS') + ' ' + out.join(''); document.body.append(pre);
}
function loop(now) {
  stepFly(now);
  const animated = !calm && !shot && focusWires.length;
  if (dirty || animated) { dirty = false; draw(now); crumbs(); point(); }
  requestAnimationFrame(loop);
}
requestAnimationFrame(loop);
draw(0); crumbs();
})().catch((e) => { const l = document.getElementById('load') || document.body; l.textContent = 'Something broke: ' + e.message; console.error(e); });
