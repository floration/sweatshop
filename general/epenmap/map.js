// Draws a top view map of a house in Epenstein3D (netscape-navigation) as a page for map.ps1 to photograph.
// The game builds a new house for every play. This is its house builder from src/epen_play.h step by step with
// the same random numbers, so a seed gives the same house here and there.
// The game's own pictures use house 5: 145 doors, he faces south. Both are checked below.
'use strict';
const fs = require('fs'), path = require('path');
const EN = 64, M64 = (1n << 64n) - 1n, f32 = Math.fround;
class Rng {
  constructor(seed) { let s = ((BigInt(seed) ^ 0x5DEECE66Dn) * 0xD6E8FEB86659FD93n) & M64; s ^= s >> 32n; s = (s * 0xD6E8FEB86659FD93n) & M64; this.s = s ^ (s >> 29n); }
  next() { this.s = (this.s + 0x9E3779B97F4A7C15n) & M64; let z = this.s; z = ((z ^ (z >> 30n)) * 0xBF58476D1CE4E5B9n) & M64; z = ((z ^ (z >> 27n)) * 0x94D049BB133111EBn) & M64; return Number(((z ^ (z >> 31n)) >> 16n) & 0xFFFFFFFFn); }
  i(n) { return n <= 1 ? 0 : this.next() % n; }
  ch(p) { return (this.next() & 0xFFFFFF) / 16777216 < f32(p); }
}
const at = (x, y) => y * EN + x, half = (n) => Math.trunc(n / 2), clamp = (v, a, b) => Math.max(a, Math.min(b, v));

function build(r) {
  const rooms = [], doors = [], props = [], wall = new Uint8Array(EN * EN).fill(1), door = new Int16Array(EN * EN).fill(-1), block = new Uint8Array(EN * EN), own = new Int16Array(EN * EN).fill(-1);
  const cut = (x, y, w, h) => {
    const across = w === h ? r.ch(0.5) : w > h, n = across ? w : h;
    if (n >= 19) {
      const a = half(n) - 1 + r.i(5) - 2;
      rooms.push(across ? { x: x + a + 1, y, w: 2, h, hall: true } : { x, y: y + a + 1, w, h: 2, hall: true });
      if (across) { cut(x, y, a, h); cut(x + a + 4, y, w - a - 4, h); } else { cut(x, y, w, a); cut(x, y + a + 4, w, h - a - 4); }
    } else if (n >= 8) {
      const a = clamp(half(n) + r.i(3) - 1, 3, n - 4);
      if (across) { cut(x, y, a, h); cut(x + a + 1, y, w - a - 1, h); } else { cut(x, y, w, a); cut(x, y + a + 1, w, h - a - 1); }
    } else rooms.push({ x, y, w, h, hall: false });
  };
  const nearDoor = (x, y) => { for (let j = -1; j <= 1; j++) for (let i = -1; i <= 1; i++) { const a = x + i, b = y + j; if (a >= 0 && b >= 0 && a < EN && b < EN && door[at(a, b)] >= 0) return true; } return false; };
  cut(1, 1, EN - 2, EN - 2);
  rooms.forEach((q, i) => { q.base = q.hall ? 0 : r.ch(0.5) ? 0 : 1 + r.i(3); for (let y = q.y; y < q.y + q.h; y++) for (let x = q.x; x < q.x + q.w; x++) { wall[at(x, y)] = 0; own[at(x, y)] = i; } });
  const links = new Map();
  for (let y = 1; y < EN - 1; y++) for (let x = 1; x < EN - 1; x++) for (let t = 0; t < 2; t++) {
    const c = at(x, y), s = t ? 1 : EN, o = t ? EN : 1; if (own[c] >= 0) continue;
    const a = own[c - s], b = own[c + s]; if (a < 0 || b < 0 || a === b || own[c - o] >= 0 || own[c + o] >= 0) continue;
    const key = Math.min(a, b) * 1000 + Math.max(a, b); if (!links.has(key)) links.set(key, { cells: [] });
    const l = links.get(key); l.a = a; l.b = b; l.tall = t !== 0; l.cells.push(c);
  }
  const all = [...links].sort((p, q) => p[0] - q[0]).map((l) => l[1]);
  for (let i = all.length; i > 1; i--) { const k = r.i(i); [all[i - 1], all[k]] = [all[k], all[i - 1]]; }
  const group = rooms.map((_, i) => i);
  for (const l of all) {
    const need = group[l.a] !== group[l.b]; if (!need && !r.ch(0.45)) continue;
    const c = l.cells[half(l.cells.length) + (l.cells.length > 3 ? r.i(3) - 1 : 0)], x = c % EN, y = Math.trunc(c / EN);
    if (!need && nearDoor(x, y)) continue;
    door[c] = doors.length; wall[c] = 200; doors.push({ x, y, tall: l.tall });
    const from = group[l.a], to = group[l.b]; group.forEach((g, i) => { if (g === from) group[i] = to; });
  }
  const pics = [];
  for (let y = 0; y < EN; y++) for (let x = 0; x < EN; x++) {
    const c = at(x, y); if (!wall[c] || wall[c] === 200) continue;
    const free = [1, -1, EN, -EN].some((s) => c + s >= 0 && c + s < EN * EN && own[c + s] >= 0);
    if (!free || nearDoor(x, y)) continue;
    if (!x || !y || x === EN - 1 || y === EN - 1) { if (r.ch(0.30)) pics.push({ x, y, kind: 'window' }); } else if (r.ch(0.13)) pics.push({ x, y, kind: r.ch(0.6) ? 'portrait' : 'banner' });
  }
  const put = (x, y, kind) => { block[at(x, y)] = 1; props.push({ x, y, kind }); };
  for (const q of rooms) {
    if (q.hall) continue;
    const kind = r.i(3);
    for (let i = 0; i < 4; i++) { const x = i & 1 ? q.x + q.w - 1 : q.x, y = i & 2 ? q.y + q.h - 1 : q.y; if (r.ch(0.55) && q.w > 3 && q.h > 3 && !nearDoor(x, y)) put(x, y, kind); }
    if (q.w >= 5 && q.h >= 5 && r.ch(0.5)) put(q.x + half(q.w), q.y + half(q.h), 3);
  }
  return { rooms, doors, props, pics, wall, door, block, own };
}
function steps(h, x, y) {
  const d = new Int32Array(EN * EN).fill(-1), q = [at(x, y)]; d[q[0]] = 0;
  for (let i = 0; i < q.length; i++) for (const s of [1, -1, EN, -EN]) { const c = q[i] + s; if (c < 0 || c >= EN * EN || d[c] >= 0 || h.block[c] || (h.wall[c] && h.wall[c] !== 200)) continue; d[c] = d[q[i]] + 1; q.push(c); }
  return d;
}
function play(seed) {
  const r = new Rng(seed), h = build(r);
  const pickRoom = (hall) => { for (;;) { const i = r.i(h.rooms.length); if (h.rooms[i].hall === hall) return i; } };
  const spot = (k) => { const q = h.rooms[k]; let a, b; for (let i = 0; i < 200; i++) { a = q.x + r.i(q.w); b = q.y + r.i(q.h); if (!h.block[at(a, b)]) break; } return [a, b]; };
  const q = h.rooms[pickRoom(true)], start = [q.x + half(q.w), q.y + half(q.h)], d = steps(h, ...start);
  const most = Math.max(1, ...d), limit = f32(most * f32(0.55));
  let baby; for (let i = 0; i < 4000; i++) { baby = spot(pickRoom(false)); if (d[at(...baby)] > limit) break; }
  const taken = new Set([at(...baby)]), oil = [];
  for (let i = 0; i < 34; i++) { const [a, b] = spot(pickRoom(false)); if (taken.has(at(a, b))) continue; taken.add(at(a, b)); const v = r.i(16); oil.push({ x: a, y: b, kind: v < 5 ? 0 : v < 9 ? 1 : v < 12 ? 2 : v < 15 ? 3 : 4 }); }
  return { h, start, east: q.w > q.h, d, limit, baby, oil, par: 20 + Math.trunc(f32(d[at(...baby)] * f32(1.1))) };
}

// ---------- check ----------
const SEED = 5, G = play(SEED), H = G.h;
if (H.doors.length !== 145 || G.east) { console.error('epenmap: house ' + SEED + ' is not the one in the game any more (' + H.doors.length + ' doors). Was src/epen_play.h changed?'); process.exit(1); }
const MANY = 1000, heatS = new Float64Array(EN * EN), heatB = new Float64Array(EN * EN);
for (let s = 1; s <= MANY; s++) { const g = s === SEED ? G : play(s); if (g.d[at(...g.baby)] <= g.limit) throw new Error('bottle too close in house ' + s); heatS[at(...g.start)]++; heatB[at(...g.baby)]++; }

// ---------- draw ----------
const Z = 22, MX = 40, MY = 116, out = [], PINK = '#ff7ab0', YEL = '#ffe060';
const rect = (x, y, w, h, c, more = '') => out.push('<rect x="' + x + '" y="' + y + '" width="' + w + '" height="' + h + '" fill="' + c + '" ' + more + '/>');
const text = (x, y, s, c = '#fff', size = 32, anchor = 'start') => out.push('<text x="' + x + '" y="' + y + '" fill="' + c + '" font-size="' + size + '" text-anchor="' + anchor + '">' + s + '</text>');
const cx = (x) => MX + (x + 0.5) * Z, cy = (y) => MY + (y + 0.5) * Z;
const WALL = ['#2438b8', '#8a8a8a', '#8a5a28', '#a03c28'], FLOOR = ['#1b2145', '#33353a', '#38291a', '#3b1f1a'], HALL = '#4a4e63';
const OILS = [['Olive oil', '#a8c040'], ['Motor oil', '#d08030'], ['Fish oil', '#50b8d8'], ['Snake oil', '#58d068'], ['Midnight oil', '#a880f0']], PTS = [100, 200, 300, 500, 1000];
const bottle = (x, y, s, c, edge = '#000') => out.push('<path transform="translate(' + x + ' ' + y + ') scale(' + s + ')" d="M-2 -8h4v3l3 3v10h-10v-10l3 -3z" fill="' + c + '" stroke="' + edge + '" stroke-width="' + 1.6 / Math.max(1, s / 1.6) + '"/>');

text(MX, 58, 'EPENSTEIN 3D', YEL, 64); text(MX, 98, 'House ' + SEED + ', seen from above', '#b8c4ff');
rect(MX, MY, EN * Z, EN * Z, WALL[0]);
for (let y = 0; y < EN; y++) for (let x = 0; x < EN; x++) {
  const c = at(x, y), o = H.own[c], X = MX + x * Z, Y = MY + y * Z;
  if (o >= 0) { rect(X, Y, Z + 0.5, Z + 0.5, H.rooms[o].hall ? HALL : FLOOR[H.rooms[o].base]); continue; }
  let base = 0; for (const s of [1, -1, EN, -EN]) { const q = c + s; if (q >= 0 && q < EN * EN && H.own[q] >= 0 && !H.rooms[H.own[q]].hall) base = H.rooms[H.own[q]].base; }
  rect(X, Y, Z + 0.5, Z + 0.5, WALL[base]);
}
// where the baby oil could have been: any free spot in a room that is far enough from the start
for (let c = 0; c < EN * EN; c++) if (H.own[c] >= 0 && !H.rooms[H.own[c]].hall && !H.block[c] && G.d[c] > G.limit) rect(MX + (c % EN) * Z, MY + Math.trunc(c / EN) * Z, Z, Z, PINK, 'opacity=".2"');
for (const d of H.doors) { rect(MX + d.x * Z, MY + d.y * Z, Z, Z, '#101010'); if (d.tall) rect(MX + d.x * Z + 7, MY + d.y * Z, 8, Z, '#20c8c8'); else rect(MX + d.x * Z, MY + d.y * Z + 7, Z, 8, '#20c8c8'); }
for (const p of H.props) if (p.kind === 3) rect(MX + p.x * Z + 2, MY + p.y * Z + 2, Z - 4, Z - 4, '#80603c'); else out.push('<circle cx="' + cx(p.x) + '" cy="' + cy(p.y) + '" r="6" fill="#707070"/>');
// the shortest way
const back = steps(H, ...G.baby); let c = at(...G.start); const way = [c], through = []; while (back[c] > 0) { c = [1, -1, EN, -EN].map((s) => c + s).find((q) => back[q] === back[c] - 1); way.push(c); if (H.door[c] >= 0) through.push(c); }
out.push('<polyline points="' + way.map((q) => cx(q % EN) + ',' + cy(Math.trunc(q / EN))).join(' ') + '" fill="none" stroke="#fff" stroke-width="4" stroke-dasharray="9 8" opacity=".9"/>');
for (const o of G.oil) bottle(cx(o.x), cy(o.y), 1, OILS[o.kind][1]);
const [sx, sy] = [cx(G.start[0]), cy(G.start[1])], [bx, by] = [cx(G.baby[0]), cy(G.baby[1])];
const tag = (x, y, s, col) => { const w = s.length * 17 + 20, right = x + 34 + w < MX + EN * Z, X = right ? x + 34 : x - 34 - w; rect(X, y - 20, w, 40, '#000', 'stroke="' + col + '" stroke-width="3"'); text(X + w / 2, y + 11, s, col, 32, 'middle'); };
const man = (x, y) => { out.push('<circle cx="' + x + '" cy="' + y + '" r="24" fill="#000" stroke="' + YEL + '" stroke-width="4"/><path d="M' + (x - 11) + ' ' + (y - 9) + 'h22l-11 21z" fill="' + YEL + '"/>'); };
const prize = (x, y) => { out.push('<circle cx="' + x + '" cy="' + y + '" r="27" fill="#fff" stroke="' + PINK + '" stroke-width="6"/>'); bottle(x, y, 2, PINK, '#802050'); };
man(sx, sy); tag(sx, sy, 'START', YEL); prize(bx, by); tag(bx, by, 'BABY OIL', PINK);

// ---------- legend ----------
const LX = MX + EN * Z + 44; let ly = MY + 26;
man(LX + 27, ly); text(LX + 72, ly + 11, 'Start, he faces south'); ly += 66;
prize(LX + 27, ly); text(LX + 72, ly + 11, 'The baby oil'); ly += 60;
rect(LX + 12, ly - 14, 30, 30, FLOOR[0]); rect(LX + 12, ly - 14, 30, 30, PINK, 'opacity=".3"'); text(LX + 72, ly + 11, 'It can be anywhere here'); ly += 46;
out.push('<path d="M' + (LX + 4) + ' ' + ly + 'h48" stroke="#fff" stroke-width="4" stroke-dasharray="9 8"/>'); text(LX + 72, ly + 11, 'Shortest way, ' + through.length + ' doors'); ly += 46;
rect(LX + 23, ly - 14, 8, 28, '#20c8c8'); text(LX + 72, ly + 11, 'Door'); ly += 60;
text(LX, ly + 11, 'Wrong oils', '#b8c4ff'); ly += 44;
OILS.forEach(([n, col], k) => { bottle(LX + 27, ly, 1.5, col); text(LX + 72, ly + 11, n); text(LX + 420, ly + 11, PTS[k], '#b8c4ff', 32, 'end'); ly += 40; });
ly += 34; text(LX, ly, 'Every game is a new house.', YEL); ly += 34; text(LX, ly, 'Over ' + MANY + ' houses:', YEL); ly += 24;
const HZ = 3.3, heat = (m, x0, col, name) => {
  // blurred, or it is only dust
  const b = new Float64Array(EN * EN); let top = 0;
  for (let y = 0; y < EN; y++) for (let x = 0; x < EN; x++) { let v = 0, n = 0; for (let j = -3; j <= 3; j++) for (let i = -3; i <= 3; i++) if (x + i >= 0 && y + j >= 0 && x + i < EN && y + j < EN) { const k = Math.exp(-(i * i + j * j) / 5); v += k * m[at(x + i, y + j)]; n += k; } b[at(x, y)] = v / n; top = Math.max(top, v / n); }
  rect(x0, ly, EN * HZ, EN * HZ, '#0a0c20', 'stroke="#4878e0" stroke-width="3"');
  for (let q = 0; q < EN * EN; q++) if (b[q] > top * 0.03) rect((x0 + (q % EN) * HZ).toFixed(1), (ly + Math.trunc(q / EN) * HZ).toFixed(1), HZ + 0.3, HZ + 0.3, col, 'opacity="' + (b[q] / top).toFixed(2) + '"');
  text(x0 + EN * HZ / 2, ly + EN * HZ + 34, name, col, 32, 'middle');
};
heat(heatS, LX, YEL, 'Start'); heat(heatB, LX + EN * HZ + 24, PINK, 'Baby oil');
// compass
const kx = MX + EN * Z - 30; out.push('<path d="M' + kx + ' 40l12 26h-24z" fill="#fff"/>'); text(kx, 98, 'N', '#fff', 32, 'middle');

const W = LX + 490, HH = MY + EN * Z + 40, font = fs.readFileSync(path.join(__dirname, '../../remi-gaillard/assets/determination.ttf')).toString('base64');
fs.mkdirSync(path.join(__dirname, 'obj'), { recursive: true });
fs.writeFileSync(path.join(__dirname, 'obj/map.html'), '<!doctype html><meta charset="utf-8"><style>@font-face{font-family:D;src:url(data:font/ttf;base64,' + font + ')}body{margin:0;background:#0c1030}text{font-family:D}</style><svg width="' + W + '" height="' + HH + '" shape-rendering="crispEdges">' + out.join('') + '</svg>');
fs.writeFileSync(path.join(__dirname, 'obj/size.txt'), W + ',' + HH);
const mid = (m, f) => { let v = 0; m.forEach((n, q) => (v += n * f(q))); return (100 * v / MANY).toFixed(0) + '%'; }, rim = (q) => Math.min(q % EN, Math.trunc(q / EN), EN - 1 - q % EN, EN - 1 - Math.trunc(q / EN));
console.log('epenmap: house ' + SEED + ', ' + H.rooms.length + ' rooms, ' + H.doors.length + ' doors, start ' + G.start + ', baby oil ' + G.baby + ', way ' + (way.length - 1) + ' steps, ' + through.length + ' doors, par ' + G.par);
console.log('epenmap: within 12 cells of the outer wall: start ' + mid(heatS, (q) => +(rim(q) < 12)) + ', baby oil ' + mid(heatB, (q) => +(rim(q) < 12)) + ' (that is ' + (100 * (1 - (40 * 40) / (64 * 64))).toFixed(0) + '% of the house)');
