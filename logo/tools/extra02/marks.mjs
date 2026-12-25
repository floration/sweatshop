// Extra batch 2: twelve more marks around X1-C (usbTypeF: "i like C best but not in love"). Old books, workshops and
// heraldry. All blackletter, uncial and lombard letters are drawn in tools/pen.mjs, not typed.
import { f, R, C, E, P, K, at, clip, grad, rng, range, bez, arc, line, box, ringD } from '../lib.mjs';
import { word, lit, blur, rough } from '../glyph.mjs';
import { write, nib, swell, dOf, Q, halo, spiral, seg, ball, bell, waist, flare } from '../pen.mjs';

const G = (a, b) => `<g ${a}>${b}</g>`, wrap = (W, b, m = 20) => ({ w: W.x1 - W.x0 + 2 * m, h: W.y1 - W.y0 + 2 * m, b: at(m - W.x0, m - W.y0, 1, b) });
const J = 'stroke-linejoin="round" stroke-linecap="round"', flip = (b, w = 400) => `<g transform="translate(${f(w)} 0) scale(-1 1)">${b}</g>`;
const sw = (p, w) => dOf([swell(p, w)]), tap = (p, w, c) => Q(sw(bez(p), bell(.6, w, .8)), c), out = (d, c, w) => K(d, c, w, J);
// one letter, scaled so that it sits centered on x, y
const big = (hand, l, x, y, s, w) => { const W = write(hand, l, { w }), ox = x - (W.x0 + W.x1) / 2 * s, oy = y - (W.y0 + W.y1) / 2 * s; return write(hand, l, { w, warp: p => [p[0] * s + ox, p[1] * s + oy] }); };
const dia = (x, y, r, c, m = '') => P(`M${f(x)} ${f(y - r)}L${f(x + r)} ${f(y)}L${f(x)} ${f(y + r)}L${f(x - r)} ${f(y)}Z`, c, m);

// ================= M VERSAL =================
const cM = { bg: '#F0E6CD', ink: '#2A2018', red: '#B3281E', blue: '#27488C' };
const curl = (x, y, r, a, dir, c, w = 2.4, turns = 1.6) => K(line(spiral(x, y, r, a, turns, dir)), c, w, J) + C(x, y, r * .15 + w * .4, c);
export const M = { id: 'M', name: 'Versal', say: 'The red and blue capitals of a handwritten Bible, with the fine penwork around them.', bg: cM.bg, ink: cM.ink,
  icon: () => { const g = big('lombard', 'G', 206, 196, 3.0), b = cM.blue, edge = range(9, i => { const y = 52 + i * 36; return curl(34, y, 15, 0, 1, b, 2.6, 1.3); }).join('');
    return K('M56 30V352C56 384 84 386 112 384C200 376 260 392 372 372', b, 3.4, J) + K('M50 40V350', b, 1.6) + edge + range(8, i => curl(96 + i * 36, 384 - 3 * Math.sin(i), 13, 180, i % 2 ? 1 : -1, b, 2.4, 1.2)).join('') +
      [[212, 138, 24, 90, 1], [247, 122, 12, 90, -1], [194, 198, 17, 0, 1], [212, 256, 24, -90, -1], [248, 268, 12, -90, 1]].map(a => curl(...a, b, 3, 1.7)).join('') + out(g.d, cM.bg, 12) + Q(g.d, cM.red); },
  text: () => { const W = write('lombard', 'GGSOFT', { track: 12 }), l = W.L.map((a, i) => { const c = i % 2 ? cM.blue : cM.red, o = i % 2 ? cM.red : cM.blue, m = (a.x0 + a.x1) / 2; return (a.l === 'O' ? curl(m, 34, 11, 90, 1, o, 1.3) + curl(m, 63, 11, -90, 1, o, 1.3) : a.l === 'G' ? curl(m + 3, 31, 7, 90, 1, o, 1.3) + curl(m + 3, 73, 6.5, -90, -1, o, 1.3) : '') + Q(a.d, c); }).join('');
    const x = W.x0; return wrap({ x0: x - 26, x1: W.x1, y0: -16, y1: 134 }, l + K(`M${x - 8} -14V104C${x - 8} 122 ${x + 6} 124 ${x + 30} 122C${x + 120} 114 ${x + 220} 130 ${x + 330} 118`, cM.blue, 1.7, J) + range(5, i => curl(x - 17, 2 + i * 21, 8, 0, 1,cM.blue, 1.3, 1.2)).join('') + range(6, i => curl(x + 40 + i * 26, 128, 7, -90, i % 2 ? 1 : -1, cM.red, 1.2, 1.2)).join('') + C(x + 336, 117, 3, cM.red)); } };

// ================= N SCRIBE =================
const cN = { bg: '#E6E0D0', ink: '#15120F', red: '#B5231A' };
export const N = { id: 'N', name: 'Scribe', say: 'One pen, one ink. Every letter is pulled with a flat nib held at 40 degrees.', bg: cN.bg, ink: cN.ink,
  icon: () => { const r = rough(.018, 4), g = big('textura', 'G', 200, 200, 3.5, 25); return r.d + G(r.u, Q(g.d, cN.ink) + Q(dOf(nib([[[262, 118], [290, 146]]], 34, 40)), cN.red)); },
  text: () => { const W = write('textura', 'GGSoft', { track: 1, w: 23 }), r = rough(.09, 1.5), e = W.x1;
    const fl = [nib([bez([[e - 10, 84], [e + 28, 78], [e + 26, 128], [e - 40, 128], [e - 160, 128], [e - 250, 108], [18, 128]], 30)], 9, 40, 1)];
    return wrap({ x0: W.x0, x1: e + 14, y0: W.y0, y1: 136 }, r.d + G(r.u, Q(W.d, cN.ink) + Q(dOf(fl[0]), cN.ink) + range(3, i => Q(dOf(nib([[[W.L[2].x + 6 + i * 20 - 30, 118], [W.L[2].x + 13 + i * 20 - 30, 125]]], 9)), cN.red)).join(''))); } };

// ================= O MARGINALIA =================
const cO = { bg: '#E3D3AC', ink: '#241A12', body: '#B9B27F', lite: '#DAD3A4', shell: '#B4472B', cream: '#F4E9CB', gold: '#D79B2E' };
const snail = () => { const o = `stroke="${cO.ink}" stroke-width="7" ${J}`, B = 'M20 356C52 340 74 326 74 292C72 262 44 246 46 216C48 188 82 180 102 200C124 222 130 268 160 296C220 336 320 318 388 356C392 366 384 372 372 372H34C18 372 12 364 20 356Z', sh = arc(236, 178, 142, 140, 0, 360, 80);
  const horn = (a, b, c, d) => K(`M${a} ${b}Q${(a + c) / 2 - 8} ${(b + d) / 2} ${c} ${d}`, cO.ink, 15, J) + K(`M${a} ${b}Q${(a + c) / 2 - 8} ${(b + d) / 2} ${c} ${d}`, cO.lite, 6, J) + C(c, d, 10, cO.cream, o) + C(c - 2, d, 3.4, cO.ink);
  const g = [...arc(236, 178, 92, 92, -40, -345, 70)];
  return horn(66, 200, 34, 128) + horn(86, 194, 82, 116) + P(B, cO.body, o) + clip(B, P('M0 352C120 340 260 346 400 356V390H0Z', cO.lite) + K('M58 226C56 250 88 268 90 300', cO.lite, 12, J)) + K('M50 236Q58 244 70 238', cO.ink, 5, J) + out(B, cO.ink, 7) +
    P(line(sh, 1), cO.shell, o) + clip(line(sh, 1), range(30, i => { const a = i / 30 * Math.PI * 2; return tap([[236 + 141 * Math.cos(a), 178 + 139 * Math.sin(a)], [236 + 132 * Math.cos(a), 178 + 130 * Math.sin(a)], [236 + 126 * Math.cos(a), 178 + 124 * Math.sin(a)], [236 + 120 * Math.cos(a + .06), 178 + 118 * Math.sin(a + .06)]], 7, cO.gold); }).join('')) +
    [[cO.ink, 11], [cO.cream, 0]].map(([c, w]) => { const d = dOf([swell(g, bell(18, 32, 1)), swell(bez([[325, 202], [322, 168], [262, 160], [240, 176], [222, 190], [232, 214], [250, 208]]), t => 20 + 10 * Math.sin(Math.PI * Math.min(1, t * 1.6)) - t * 5), ball(325, 201, 10), ball(250, 206, 10)]); return (w ? out(d, c, w) : '') + Q(d, c); }).join(''); };
export const O = { id: 'O', name: 'Marginalia', say: 'Monks filled their margins with snails, often fighting knights. This one won.', bg: cO.bg, ink: cO.ink, icon: snail,
  text: () => { const W = write('uncial', 'GGSOFT', { track: 7, kern: { 5: 9 } }), s = .2, r = rough(.09, 1.1); return wrap({ ...W, x1: W.x1 + 4, y0: -78 }, r.d + G(r.u, Q(W.d, cO.ink)) + at(W.L[4].x + 32, -72, s, flip(snail())) + K(`M${W.x0 + 6} -4C${W.x0 + 90} -14 ${W.x0 + 210} 2 ${W.L[4].x + 26} 0`, cO.shell, 2.2, J + ' stroke-dasharray="1 7"')); } };

// ================= P ISLAND =================
const cP = { bg: '#EADFBF', ink: '#1B1A1E', red: '#B8321F', yel: '#E3AE35', grn: '#3F7F6B', cream: '#F5ECD3', pur: '#6B4168' };
export const Pp = { id: 'P', name: 'Island Book', say: 'Knotwork and red dots, after the Irish gospel books of around the year 800.', bg: cP.bg, ink: cP.ink,
  icon: () => { const n = 9, A = 17, R0 = 158, pt = (q, s) => { const r = R0 + s * A * Math.sin(n * q); return [200 + r * Math.cos(q), 200 + r * Math.sin(q)]; }, run = (s, a, b, m) => range(m + 1, i => pt(a + (b - a) * i / m, s)), rib = (p, c, cap = 'butt') => K(line(p), cP.ink, 19, `stroke-linecap="${cap}"`) + K(line(p), c, 12.5, `stroke-linecap="square"`);
    const z = Math.PI / n, over = range(2 * n, k => k % 2 ? '' : rib(run(-1, k * z - z * .36, k * z + z * .36, 14), cP.yel)).join('');
    const g = big('uncial', 'G', 202, 206, 1.62, 21), hal = halo(g.L[0].C, 10, 8.6);
    return C(200, 200, 192, cP.ink) + rib(run(-1, 0, Math.PI * 2.001, 360), cP.yel) + rib(run(1, 0, Math.PI * 2.001, 360), cP.grn) + over + C(200, 200, 127, cP.ink) + C(200, 200, 121, cP.cream) + K(ringD(200, 200, 186), cP.red, 5) + hal.map(p => C(p[0], p[1], 2.7, cP.red)).join('') + Q(g.d, cP.ink); },
  text: () => { const W = write('uncial', 'GGSOFT', { track: 17, w: 20, kern: { 5: 10 } }), h = halo(W.L.flatMap(a => a.C), 7.5, 5.6).filter(p => !W.L.some((a, i) => i < 2 && Math.abs(p[0] - a.x - 50) < 28 && Math.abs(p[1] - 48) < 38 || i === 3 && Math.hypot(p[0] - a.x - 46, p[1] - 50) < 30)), cs = { 0: cP.yel, 1: cP.grn, 3: cP.red };
    const fill = [0, 1, 3].map(i => { const x = W.L[i].x; return i === 3 ? E(x + 46, 50, 32, 40, cP.yel) : P(line([...arc(x + 46, 50, 32, 40, -52, -180, 24), [x + 14, 54], [x + 62, 54]], 1), cs[i]); }).join('');
    const o = W.L[3].x + 46; return wrap({ ...W, x0: W.x0 - 9, x1: W.x1 + 9, y0: W.y0 - 9, y1: W.y1 + 9 }, fill + range(3, k => at(o, 50, 1, K(line(spiral(0, -11, 9, 90, 1.2)), cP.ink, 2.6, J), k * 120)).join('') + Q(W.d, cP.ink) + h.map(p => C(p[0], p[1], 1.6, cP.red)).join('')); } };

// ================= Q WOODCUT =================
const cQ = { bg: '#DDD8CB', ink: '#191614', red: '#A5301F' };
const leaf = 'M0 0C6 -16 14 -10 18 -22C24 -14 32 -20 42 -14C36 -8 42 -2 52 0C42 2 36 8 42 14C32 20 24 14 18 22C14 10 6 16 0 0Z';
const scroll = (x, y, r, a, dir, c, w = 8, n = 5) => { const p = spiral(x, y, r, a, 1.35, dir); return Q(sw(p, t => w * (1 - t * .5)), c) + range(n, i => { const j = 3 + i * 8, q = p[j], z = p[j + 1], d = Math.atan2(z[1] - q[1], z[0] - q[0]) * 180 / Math.PI - dir * 62; return at(q[0], q[1], r / 85 * (1 - i * .1), P(leaf, c), d); }).join('') + range(6, i => { const t = i * Math.PI / 3; return C(x + r * .17 * Math.cos(t), y + r * .17 * Math.sin(t), r * .12, c); }).join(''); };
export const Qq = { id: 'Q', name: 'Woodcut', say: 'The first letter of a chapter in an early printed book, cut in pear wood and inked too much.', bg: cQ.bg, ink: cQ.ink,
  icon: () => { const r = rough(.035, 5, 5), W = word('VelvetRope-Bold', 'G'), s = 2.45, q = rng(3), gx = 200 - (W.x0 + W.x1) / 2 * s, gy = 200 - (W.y0 + W.y1) / 2 * s, g = at(gx, gy, s, K(W.d, cQ.ink, 7, J) + P(W.d, cQ.bg));
    return r.d + G(r.u, R(18, 18, 364, 364, cQ.ink) + K(line(box(31, 31, 338, 338), 1), cQ.bg, 5) + clip(line(box(38, 38, 324, 324), 1), range(260, () => C(38 + q() * 324, 38 + q() * 324, 1.9, cQ.bg)).join('') + [[96, 92, 56, 150, 1], [306, 94, 54, 30, -1], [94, 308, 56, 200, -1], [306, 308, 54, -30, 1]].map(a => scroll(...a, cQ.ink, 24, 0) + scroll(...a, cQ.bg)).join('')) + g); },
  text: () => { const W = word('SundayPaper-Bold', 'GGSoft', { track: 4, kern: { 4: 3, 5: 8 }, warp: (x, y, i) => [x, y + [0, 1.6, -1, 1, -.8, 1.4][i]] }), r = rough(.11, 1.9, 7), wear = rng(9), fl = x => at(x + 22, 56, 1, range(4, i => at(0, 0, 1, P('M0 -5C-9 -10 -8 -20 0 -27C8 -20 9 -10 0 -5Z', cQ.red) + dia(0, -15, 3, cQ.bg), i * 90) + at(0, 0, 1, dia(0, -13, 3.4, cQ.red), 45 + i * 90)).join('') + C(0, 0, 3.4, cQ.red));
    return wrap({ x0: W.x0 - 66, x1: W.x1 + 66, y0: W.y0 - 4, y1: W.y1 + 4 }, r.d + G(r.u, P(W.d, cQ.ink) + W.L.map(a => clip(a.d, range(16, () => C(a.x0 + wear() * (a.x1 - a.x0), a.y0 + wear() * 100, .6 + wear() * 1.1, cQ.bg)).join(''))).join('') + fl(W.x1 + 16, 1) + `<g transform="translate(${f(W.x0 - 16)} 0) scale(-1 1)">${fl(0, 1)}</g>`)); } };

// ================= R SEAL =================
const cR = { bg: '#EFE8D8', ink: '#1D1712', wax: '#B3231F', dk: '#8E1A19' };
const seal = (small) => { const q = rng(14), pts = range(18, i => { const a = i / 18 * Math.PI * 2, k = 170 + q() * 24; return [200 + k * Math.cos(a), 200 + k * Math.sin(a)]; }), m = i => { const a = pts[i % 18], b = pts[(i + 1) % 18]; return `${f((a[0] + b[0]) / 2)} ${f((a[1] + b[1]) / 2)}`; }, d = 'M' + m(0) + pts.map((_, i) => `Q${f(pts[(i + 1) % 18][0])} ${f(pts[(i + 1) % 18][1])} ${m(i + 1)}`).join('') + 'Z';
  const a = lit({ round: 13, high: 17, shine: .5, tight: 22, gain: 1.14, drop: [5, 9, 8, .4] }), b = lit({ round: 5, high: -9, shine: .3, tight: 20, gain: 1.3 }), c = lit({ round: 3, high: 9, shine: .5, tight: 20, gain: 1.18, drop: [3, 5, 3, .4] }), g = big('textura', 'G', 200, 200, small ? 1.85 : 1.72, 24);
  return a.d + b.d + c.d + G(a.u, P(d, cR.wax)) + G(b.u, C(200, 200, 136, cR.dk)) + G(c.u, K(ringD(200, 200, 120), cR.wax, 7) + Q(g.d, cR.wax) + (small ? '' : range(28, i => { const t = i / 28 * Math.PI * 2; return C(200 + 105 * Math.cos(t), 200 + 105 * Math.sin(t), 3.6, cR.wax); }).join(''))); };
export const Rr = { id: 'R', name: 'Sealed', say: 'Red wax pressed onto a letter. The seal is the icon and also the O.', bg: cR.bg, ink: cR.ink, icon: () => seal(0),
  text: () => { const W = write('textura', 'GGSoft', { track: 2, w: 21, gap: { 3: 92 }, kern: { 4: 2 } }), r = rough(.09, 1.2), o = W.L[3]; return wrap({ ...W, y1: 112 }, r.d + G(r.u, Q(W.d, cR.ink)) + at(o.x - 1, 18, .235, seal(1))); } };

// ================= S BLACK HOURS =================
const cS = { bg: '#15161A', ink: '#EBD9A8', gold: '#D9A441', teal: '#1E5A60', lite: '#5FA39B', rose: '#B5483F' };
const smooth = (r, h) => lit({ round: r, high: h, grain: [.03, .07], shine: .42, tight: 16, gain: 1.16 });
export const S = { id: 'S', name: 'Black Hours', say: 'A prayer book on black vellum: gold letters, teal leaves, made to be read by candle.', bg: cS.bg, ink: cS.ink,
  icon: () => { const l = smooth(3, 7), g = big('textura', 'G', 200, 200, 2.55, 24), fr = line(box(14, 14, 372, 372), 1) + line(box(32, 32, 336, 336), 1), v = (a, c) => scroll(...a, c, 7), A = [[92, 96, 46, 170, 1], [312, 92, 44, 20, -1], [90, 306, 44, 190, -1], [312, 308, 46, -10, 1]];
    return l.d + R(14, 14, 372, 372, cS.teal) + A.map((a, i) => v(a, i % 3 ? cS.lite : cS.lite) + C(a[0], a[1], 8, cS.rose)).join('') + G(l.u, P(fr, cS.gold)) + out(g.d, '#0D1A1D', 16) + G(l.u, Q(g.d, cS.gold)); },
  text: () => { const W = write('textura', 'GGSoft', { track: 4, w: 23 }), l = smooth(1.5, 3.6), e = W.x1, m = (W.x0 + e) / 2, side = Q(sw(bez([[m - 16, 128], [m - 80, 116], [m - 130, 144], [m - 190, 126]]), bell(.8, 3)), cS.gold) + scroll(m - 60, 130, 11, 0, -1, cS.lite, 2.4, 4) + scroll(m - 128, 126, 11, 0, 1, cS.lite, 2.4, 4);
    return wrap({ x0: W.x0, x1: e, y0: W.y0, y1: 146 }, l.d + G(l.u, Q(W.d, cS.gold)) + side + `<g transform="translate(${f(2 * m)} 0) scale(-1 1)">${side}</g>` + dia(m, 129, 8, cS.rose)); } };

// ================= T RELIQUARY =================
const cT = { bg: '#3A1420', ink: '#F0DCAE', gold: '#D7A03A', grn: '#1F6B52' };
const gem = (x, y, r, c) => { const g = lit({ round: r * .32, high: r * .55, shine: 1.1, tight: 26, gain: 1.45 }); return C(x, y, r * 1.34, '#7A4E12') + K(ringD(x, y, r * 1.2), '#F2CC74', r * .2) + g.d + G(g.u, E(x, y, r, r, c)) + E(x - r * .32, y - r * .36, r * .24, r * .16, '#fff', 'opacity=".85"'); };
export const Tt = { id: 'T', name: 'Reliquary', say: 'Goldsmith work: a heavy gold capital set with stones, on green enamel.', bg: cT.bg, ink: cT.ink,
  icon: () => { const l = smooth(5, 10), g = big('lombard', 'G', 204, 200, 2.35), e = lit({ round: 4, high: -5, shine: .22, tight: 30, gain: 1.15 });
    return l.d + e.d + G(l.u, C(200, 200, 190, cT.gold)) + G(e.u, C(200, 200, 160, cT.grn)) + G(l.u, range(40, i => { const a = i / 40 * Math.PI * 2; return C(200 + 175 * Math.cos(a), 200 + 175 * Math.sin(a), 8.5, cT.gold); }).join('')) + out(g.d, '#0F3A2D', 9) + G(l.u, Q(g.d, cT.gold)) + gem(130, 200, 19, '#C21F33') + gem(142, 140, 11, '#2F6FC4') + gem(142, 260, 11, '#2F6FC4') + gem(281, 214, 12, '#C21F33'); },
  text: () => { const W = write('lombard', 'GGSOFT', { track: 9 }), l = smooth(2.4, 5), r = '#C21F33', b = '#2F6FC4', x = i => W.L[i].x; return wrap(W, l.d + out(W.d, '#1E070E', 5) + G(l.u, Q(W.d, cT.gold)) +
    [[x(0) + 12, 50, 7.4, r], [x(0) + 17, 25, 4, b], [x(0) + 17, 75, 4, b], [x(1) + 12, 50, 7.4, '#2B8A5F'], [x(1) + 17, 25, 4, r], [x(1) + 17, 75, 4, r], [x(2) + 42, 50, 7, b], [x(3) + 15, 50, 7, r], [x(3) + 79, 50, 7, r], [x(4) + 25, 50, 5, b], [x(5) + 42, 50, 5, r]].map(a => gem(...a)).join('')); } };

// ================= U MOON =================
const cU = { bg: '#DDB45A', ink: '#1E1B26', blue: '#2C4567', cream: '#F6E8C3', red: '#B8412C', yel: '#E9B63F' };
const star = (x, y, r, c, n = 8) => P(line(range(n * 2, i => { const a = i / n * Math.PI - Math.PI / 2, k = i % 2 ? r * .38 : (i % 4 ? r * .7 : r); return [x + k * Math.cos(a), y + k * Math.sin(a)]; }), 1), c);
export const U = { id: 'U', name: 'The Moon', say: 'From an old deck of fortune cards: the moon is a sleeping G.', bg: cU.bg, ink: cU.ink,
  icon: () => { const g = [swell(arc(214, 200, 98, 118, -36, -326, 70), bell(10, 104, 1.1)), swell(seg([298, 282], [298, 206]), flare(14, 24, 1.5)), swell(seg([312, 208], [216, 208]), flare(20, 14, 2))], d = dOf(g), r = rough(.03, 3);
    return r.d + G(r.u, R(18, 18, 364, 364, cU.ink, 26) + R(27, 27, 346, 346, cU.cream, 19) + R(39, 39, 322, 322, cU.blue, 11) + out(d, cU.ink, 13) + at(5, 5, 1, '') + Q(d, cU.yel) + clip(d, P('M52 60H92C64 150 64 260 100 350H40Z', cU.red, 'opacity=".55"') + C(134, 236, 15, cU.red, 'opacity=".75"'), 'nonzero') +
      K('M98 190Q120 208 144 190', cU.ink, 7, J) + [[104, 198, 98, 208], [120, 201, 119, 213], [137, 197, 142, 207]].map(q => K(`M${q[0]} ${q[1]}L${q[2]} ${q[3]}`, cU.ink, 4.5, J)).join('') + K('M94 168Q118 154 144 168', cU.ink, 5, J) + K('M122 264Q138 272 150 258', cU.ink, 6, J) + star(228, 152, 21, cU.cream) + star(322, 84, 22, cU.cream) + star(76, 76, 16, cU.cream) + star(334, 330, 16, cU.cream) + C(232, 264, 5, cU.cream) + C(74, 330, 5, cU.cream) + C(344, 142, 4, cU.cream)); },
  text: () => { const W = word('Questbook-Bold', 'GGSOFT', { track: 9 }), o = W.L[3], x = (o.x0 + o.x1) / 2, r = rough(.08, 1.6), l = W.L.filter((_, i) => i !== 3).map(a => a.d).join('');
    const sun = range(16, i => at(x, 50, 1, i % 2 ? K('M0 -37C5 -43 -5 -48 0 -57', cU.ink, 4, J) : P('M-7 -36L0 -60L7 -36Z', cU.ink), i * 22.5)).join('') + C(x, 50, 35, cU.ink) + C(x, 50, 30, cU.red) + K(`M${x - 17} 45Q${x - 11} 39 ${x - 5} 45M${x + 5} 45Q${x + 11} 39 ${x + 17} 45M${x} 45L${x - 3} 57H${x + 2}M${x - 9} 65Q${x} 71 ${x + 9} 65`, cU.cream, 3, J);
    return wrap({ ...W, y0: -12, y1: 112 }, r.d + G(r.u, at(3, 3, 1, P(l, cU.cream)) + P(l, cU.ink) + sun)); } };

// ================= V GAGGLE =================
const cV = { bg: '#2E5A43', ink: '#14201A', white: '#F7F0DC', sh: '#C9CDB6', beak: '#E08A2C', red: '#A93226' };
const goose = () => { const o = cV.ink, neck = bez([[286, 86], [258, 34], [150, 26], [104, 104], [76, 156], [76, 220], [104, 272], [140, 334], [240, 344], [300, 312], [332, 294], [350, 268], [362, 236]], 30), w = t => t < .33 ? 44 + 12 * t : t < .72 ? 48 + 62 * Math.sin((t - .33) / .39 * Math.PI / 2) : 110 * Math.pow(1 - (t - .72) / .28, .75) + 4;
  const body = sw(neck, w), head = E(290, 92, 34, 27, 'X'), wing = 'M352 262C352 214 316 196 270 200L186 206C204 214 216 218 226 220L196 232C214 238 228 240 238 240L216 256C236 260 252 260 262 258L250 276C292 292 344 300 352 262Z', beak = 'M314 76C336 76 356 84 374 98C356 100 344 100 330 100C342 106 350 112 356 120C338 122 320 118 310 110Z', legs = 'M190 360L184 418M184 418L156 428M184 418L186 432M184 418L208 428M252 360L258 418M258 418L230 428M258 418L260 432M258 418L282 428';
  const fill = K(legs, o, 21, J) + K(legs, cV.beak, 9, J) + P(beak, cV.beak, `stroke="${o}" stroke-width="14" ${J}`) + out(body, o, 14) + head.replace('fill="X"', `fill="${o}" stroke="${o}" stroke-width="14"`) + P(wing, cV.white, `stroke="${o}" stroke-width="14" ${J}`);
  return fill + P(beak, cV.beak) + K('M322 100H338', o, 4, J) + Q(body, cV.white) + clip(body, Q(sw(neck.slice(40).map(p => [p[0] - 8, p[1] + 44]), bell(0, 40, .7)), cV.sh), 'nonzero') + head.replace('X', cV.white) + P(wing, cV.white, `stroke="${o}" stroke-width="7" ${J}`) + K('M226 220H300M238 240H304M262 258H310', o, 6, J) + C(296, 84, 6.5, o); };
export const V = { id: 'V', name: 'Gaggle', say: 'A goose looking over its own back is a G. Two geese are GG.', bg: cV.bg, ink: cV.white,
  icon: () => at(18, 0, .895, goose()),
  text: () => { const W = write('lombard', 'SOFT', { track: 9 }), s = .335; return { w: 292 + W.x1 + 16, h: 168, b: at(4, 10, s, goose()) + at(136, 10, s, goose()) + at(284, 31, 1,out(W.d, cV.ink, 9) + Q(W.d, cV.white)) }; } };

// ================= W LOCKSMITH =================
const cW = { bg: '#C9BC9C', ink: '#241E18', brass: '#B98A35', iron: '#403B37' };
const keyShape = c => K(ringD(0, 0, 78), c, 25) + [[-90, 0], [-180, 0], [0, 0]].map(([a]) => C(90 * Math.cos(a * Math.PI / 180) * 1.1, 90 * Math.sin(a * Math.PI / 180) * 1.1, 19, c)).join('') + R(-23, 86, 46, 15, c, 6) + R(-17, 108, 34, 11, c, 5) + R(-15, 90, 30, 186, c, 8) + P('M8 160H98V186H76V204H98V262H68V240H48V262H8Z', c);
export const Ww = { id: 'W', name: 'Locksmith', say: 'A big old door key with the G in its handle. In the word it hangs in place of the O.', bg: cW.bg, ink: cW.ink,
  icon: () => { const l = lit({ round: 4, high: 9, grain: [.05, .08], shine: .42, tight: 16, gain: 1.14, drop: [5, 8, 5, .42] }), g = big('textura', 'G', 0, 0, 1.2, 27); return l.d + G(l.u, at(140, 140, 1.13, keyShape(cW.brass), -45) + at(140, 140, 1.13, Q(g.d, cW.brass))); },
  text: () => { const W = write('textura', 'GGSoft', { track: 2, w: 23, gap: { 3: 68 }, kern: { 4: 3 } }), l = lit({ round: 1.6, high: 4, grain: [.1, .07], shine: .3, gain: 1.15, drop: [2, 3, 2, .4] }), k = lit({ round: 1.6, high: 4, shine: .42, tight: 16, gain: 1.16, drop: [2, 3, 2, .4] }), o = W.L[3];
    return wrap({ ...W, y1: 170 }, l.d + k.d + G(l.u, Q(W.d, cW.iron)) + G(k.u, at(o.x + 33, 66, .36, keyShape(cW.brass)))); } };

// ================= X PAPERBACK =================
const cX = { bg: '#2B1735', ink: '#F3DDB0', edge: '#0E0714' };
const blade = (x, y, len, w) => { const g = grad([[0, '#F4F8FA'], [.49, '#C3D0DA'], [.5, '#6E8297'], [1, '#A9BAC8']], 1, 0), h = grad([[0, '#F9D977'], [1, '#A4591C']]), o = `stroke="${cX.edge}" stroke-width="${f(w * .32)}" ${J}`, b = `M${x - w / 2} ${y}H${x + w / 2}L${x + w * .4} ${y + len - w}L${x} ${y + len}L${x - w * .4} ${y + len - w}Z`, gd = `M${x - w * 2} ${y - w * .5}Q${x} ${y + w * .1} ${x + w * 2} ${y - w * .5}L${x + w * 2.15} ${y + w * .35}Q${x} ${y + w * .75} ${x - w * 2.15} ${y + w * .35}Z`, gr = `M${x - w * .28} ${y - w * 1.9}H${x + w * .28}V${y}H${x - w * .28}Z`;
  return g.d + h.d + P(b, g.u, o) + P(gr, '#7A2B2B', o) + P(gd, h.u, o) + C(x, y - w * 2.1, w * .5, h.u, o); };
export const X = { id: 'X', name: 'Paperback', say: 'The cover of a fat 1983 fantasy novel, with a sword for a T.', bg: cX.bg, ink: cX.ink,
  icon: () => { const G0 = big('lombard', 'G', 186, 200, 3.5), g = { d: dOf(G0.L[0].C.slice(0, 1)) }, c = grad([[0, '#FFF1C2'], [.42, '#EDA73C'], [.5, '#8E3A1C'], [.62, '#D9772C'], [1, '#FBE19A']]); return c.d + at(7, 9, 1, out(g.d, cX.edge, 20)) + out(g.d, cX.edge, 18) + out(g.d, '#F7E3A8', 6) + Q(g.d, c.u) + at(290, 246, 1, blade(0, 0, 200, 38), 90) + star(92, 96, 26, '#FFFBEA', 4); },
  text: () => { const W = word('Kingsmark-Bold', 'GGSOF', { track: 7, warp: (x, y) => { const t = (x - 235) / 235, k = 1 + .26 * t * t; return [x, 50 + (y - 50) * k]; } }), c = grad([[0, '#FFF1C2'], [.42, '#EDA73C'], [.5, '#8E3A1C'], [.62, '#D9772C'], [1, '#FBE19A']]), x = W.x1 + 34;
    return wrap({ x0: W.x0 - 8, x1: x + 42, y0: -40, y1: 170 }, c.d + at(3, 4, 1, out(W.d, cX.edge, 9)) + out(W.d, cX.edge, 9) + out(W.d, '#F7E3A8', 3) + W.L.map(a => P(a.d, c.u)).join('') + blade(x, 6, 160, 17) + star(W.L[0].x0 + 14, 8, 12, '#FFFBEA', 4)); } };

export default [M, N, O, Pp, Qq, Rr, S, Tt, U, V, Ww, X];
