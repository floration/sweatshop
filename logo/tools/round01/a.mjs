// Concepts 1 to 4: Color Bars, Star Atlas, Break It, Drawing Office
import { f, R, C, E, P, K, T, at, fit, poly, box, ringD, ringG, arc, bez, line, vstroke, sLine, clip, grad, radial, shadow, rng, range, mix } from '../lib.mjs';

// ================= 1 COLOR BARS =================
const BAR = {
  G: [[0, 0], [110, 0], [110, 86], [72, 86], [72, 40], [38, 40], [38, 220], [72, 220], [72, 152], [55, 152], [55, 112], [110, 112], [110, 260], [0, 260]],
  S: [[0, 0], [110, 0], [110, 84], [72, 84], [72, 40], [38, 40], [38, 110], [110, 110], [110, 260], [0, 260], [0, 176], [38, 176], [38, 220], [72, 220], [72, 150], [0, 150]],
  F: [[0, 0], [110, 0], [110, 40], [38, 40], [38, 110], [98, 110], [98, 150], [38, 150], [38, 260], [0, 260]],
  T: [[0, 0], [110, 0], [110, 40], [74, 40], [74, 260], [36, 260], [36, 40], [0, 40]],
};
const barD = (l, x) => l === 'O' ? poly(box(0, 0, 110, 260), x) + poly(box(38, 40, 34, 180), x) : poly(BAR[l], x);
const c1 = { bg: '#131318', text: '#EFEADB', main: '#E8C233', w: '#EFEADB', y: '#E8C233', c: '#45B5B8', g: '#57A651', m: '#C7559F', r: '#D43C30', b: '#3247B8' };
const keys = ['w', 'y', 'c', 'g', 'm', 'r'];
const bars = (word, p) => ({ w: word.length * 116 - 6, h: 260, b: [...word].map((l, i) => P(barD(l, i * 116), p[keys[i]])).join('') });
const tv = (x, y, s, pic) => { const g = grad([[0, '#4A4540'], [1, '#23201F']]); return at(x, y, s, g.d + K('M150 -4L96 -92M170 -4L232 -84', '#6B655D', 5) + C(96, -92, 7, '#6B655D') + C(232, -84, 7, '#6B655D') + R(0, 0, 320, 262, g.u, 26) + R(18, 18, 226, 206, '#0A0A0D', 34) +
  clip('M56 26H206Q236 26 236 56V186Q236 216 206 216H56Q26 216 26 186V56Q26 26 56 26Z', pic + range(48, i => R(20, 26 + i * 4, 220, 1.4, '#000', 0, 'opacity=".28"')).join('') + P('M26 26H150Q60 60 26 170Z', '#fff', 'opacity=".07"')) +
  C(282, 56, 19, '#17150F') + C(282, 56, 19, 'none', 'stroke="#8C8474" stroke-width="3"') + K('M282 56L292 42', '#EFEADB', 4) + C(282, 108, 13, '#17150F') + range(7, i => R(262, 146 + i * 10, 40, 4, '#17150F')).join('') + R(44, 262, 26, 16, '#1A1817') + R(250, 262, 26, 16, '#1A1817')); };
export const one = {
  n: 1, name: 'Color Bars', idea: 'A TV station that never signs off: six letters, six color bars. From the broadcasts in multiplayer64, twilight and DIALBALL.',
  H: 'Skyscraper-Bold', T: 'Cityplanner-Regular', caps: true, C: c1, light: '#EFEADB', inkOn: '#131318', dark: '#131318', paperOn: '#EFEADB',
  pal: [['off air', '#131318', 'background'], ['bone', '#EFEADB', 'text'], ['signal', '#E8C233', 'main'], ['cyan', '#45B5B8', 'support'], ['magenta', '#C7559F', 'support'], ['red', '#D43C30', 'accent']],
  say: 'Stay tuned. The next game starts in five seconds.', tool: 'tracker', game: "DIALBALL '27", toolSize: 72, gameSize: 62, ggScale: 1.2,
  logo: p => bars('GGSOFT', p), gg: p => bars('GG', p), panel: { bg: '#2A2A33', text: '#EFEADB', C: c1 },
  icon: () => R(0, 0, 160, 160, c1.bg) + clip(poly([[18, 18], [142, 18], [142, 62], [102, 62], [102, 54], [58, 54], [58, 106], [102, 106], [102, 98], [80, 98], [80, 74], [142, 74], [142, 142], [18, 142]]),
    ['w', 'y', 'c', 'g', 'm', 'r'].map((k, i) => R(18 + i * 20.67, 0, 21, 160, c1[k])).join('')),
  banner: () => {
    let b = R(0, 0, 1500, 500, c1.bg); const s = 1.27;
    keys.forEach((k, i) => { const g = grad([[0, c1[k], .62], [1, c1[k], .1]]); const x = 70 + i * 116 * s; b += g.d + R(x, 86 + 260 * s, 110 * s, 90, g.u); });
    b += at(70, 60, s, bars('GGSOFT', c1).b);
    b += R(0, 470, 1500, 30, '#0A0A0D') + range(25, i => R(i * 60, 470, 60, 30, [c1.b, c1.bg, c1.m, c1.bg, c1.c, c1.bg, c1.w][i % 7])).join('');
    const r = rng(4), hills = P('M20 170L70 128L108 156L160 100L240 168V220H20Z', '#23356B') + P('M20 190Q90 150 150 186T240 178V220H20Z', '#131A3A');
    const pic = R(20, 20, 220, 200, '#C7559F') + R(20, 20, 220, 70, '#3247B8') + C(196, 122, 20, '#E8C233') + hills + T(130, 84, 40, 'READY?', c1ne, '#EFEADB', 'text-anchor="middle"');
    const test = R(20, 20, 220, 200, '#8C8F94') + range(12, i => R(20 + i * 20, 20, 1.5, 200, '#EFEADB') + R(20, 26 + i * 20, 220, 1.5, '#EFEADB')).join('') + C(131, 121, 80, '#EFEADB') + clip(ringD(131, 121, 76), keys.map((k, i) => R(55 + i * 25.4, 40, 26, 80, c1[k])).join('') + R(50, 120, 170, 90, c1.bg) + range(7, i => R(55 + i * 22, 160, 22, 22, mix('#131318', '#EFEADB', i / 6))).join('') + T(131, 152, 30, 'CH 2', c1ne, '#EFEADB', 'text-anchor="middle"'));
    const snow = R(20, 20, 220, 200, '#55585E') + range(900, () => R(22 + r() * 216, 22 + r() * 196, 5, 3, r() < .5 ? '#D8DADD' : '#1C1D21')).join('');
    return b + R(1020, 446, 430, 24, '#3A332C') + tv(1050, 166, 1.0, pic) + tv(1250, 326, .44, snow);
  },
};
const c1ne = one.H;

// ================= 2 STAR ATLAS =================
const c2 = { bg: '#F3ECD8', text: '#1B2647', main: '#1B2647', accent: '#8C2A2A', gold: '#B08A3C', sky: '#C9D3D6', hole: '#F3ECD8', a: '#1B2647' };
const S2 = bez([[62, 27], [57, 9], [46, 1.8], [35, 1.8], [19, 1.8], [9, 12], [9, 26], [9, 54], [66, 44], [66, 73], [66, 89], [52, 98.2], [36, 98.2], [19, 98.2], [10, 87], [6, 70]], 30);
const DID = {
  G: { w: 101, d: vstroke(arc(47, 50, 38, 48.3, -38, -322, 90), (t, v) => 3.4 + 20 * v ** 2.2 * (t > .1 && t < .82 ? 1 : .15)) + poly([[80, 2], [83, 2], [83, 37], [80, 37], [66, 9]].reverse()) + poly([[62, 54], [98, 54], [98, 57.4], [90, 57.4], [90, 96], [87, 96], [68, 84], [68, 57.4], [62, 57.4]].reverse()) }, // reversed: same direction as vstroke, or overlaps cancel out
  S: { w: 73, d: vstroke(S2, t => 3.4 + 21 * Math.sin(Math.PI * Math.min(1, Math.max(0, (t - .12) / .76))) ** 1.6) + poly([[61, 2], [64, 2], [64, 34], [61, 34], [54, 12]].reverse()) + poly([[4, 66], [7, 66], [15, 88], [7, 98], [4, 98]].reverse()) },
  O: { w: 94, d: ringO(47, 50, 46, 50, 24, 46.6) },
  F: { w: 76, d: poly([[4, 0], [74, 0], [74, 32], [71, 32], [62, 3.4], [38, 3.4], [38, 47], [52, 47], [57, 33], [60, 33], [60, 65], [57, 65], [52, 50.4], [38, 50.4], [38, 96.6], [50, 96.6], [50, 100], [4, 100], [4, 96.6], [15, 96.6], [15, 3.4], [4, 3.4]]) },
  T: { w: 84, d: poly([[2, 0], [84, 0], [84, 32], [81, 32], [71, 3.4], [54.5, 3.4], [54.5, 96.6], [67, 96.6], [67, 100], [19, 100], [19, 96.6], [31.5, 96.6], [31.5, 3.4], [15, 3.4], [5, 32], [2, 32]]) },
};
function ringO(cx, cy, a, b, c, d) { const e = (x, y) => `M${cx - x} ${cy}A${x} ${y} 0 1 1 ${cx + x} ${cy}A${x} ${y} 0 1 1 ${cx - x} ${cy}Z`; return e(a, b) + e(c, d); }
const did = (word, p, lines = true) => { let x = 4, b = ''; for (const l of word) { const g = DID[l], c = l === 'G' ? p.accent : p.main;
  b += at(x, 0, 1, at(4, 4, 1, K(g.d, c, 2.2) + P(g.d, p.bg, l === 'O' ? '' : 'style="fill-rule:nonzero"')) + K(g.d, p.bg, 3.4) + P(g.d, c, l === 'O' ? '' : 'style="fill-rule:nonzero"') + (lines ? clip(g.d, range(17, i => R(-5, 3 + i * 3.4, 120, 1.75 - i * .1, p.hole)).join(''), l === 'O' ? 'evenodd' : 'nonzero') : '')); x += g.w + 8; } return { w: x - 2, h: 105, b }; };
// A rosette like on old money.
const rosette = (cx, cy, r, c, w, n = 24, k = 10) => range(k, j => K(line(range(361, i => { const a = i * Math.PI / 180, q = r * (.8 + .2 * Math.cos(n * a / 2 + j * Math.PI / k * 2)); return [cx + q * Math.cos(a), cy + q * Math.sin(a)]; }), true), c, w)).join('');
const globe = (cx, cy, r, seed) => { const q = rng(seed); let b = C(cx, cy, r + 26, c2.bg) + rosette(cx, cy, r + 26, c2.a, .7, 90, 4) + C(cx, cy, r + 4, c2.bg) + C(cx, cy, r + 4, 'none', `stroke="${c2.a}" stroke-width="2.4"`) + C(cx, cy, r, c2.sky);
  b += range(5, i => K(`M${cx} ${cy - r}A${f(r * (i + .5) / 5)} ${r} 0 0 0 ${cx} ${cy + r}M${cx} ${cy - r}A${f(r * (i + .5) / 5)} ${r} 0 0 1 ${cx} ${cy + r}`, c2.a, .8)).join('') + range(7, i => { const y = r * (i - 3) / 3.7, x = Math.sqrt(r * r - y * y); return K(`M${f(cx - x)} ${f(cy + y)}Q${cx} ${f(cy + y * 1.25)} ${f(cx + x)} ${f(cy + y)}`, c2.a, .8); }).join('');
  b += clip(ringD(cx, cy, r), range(46, i => K(`M${cx + r * .1 + i * 3.4} ${cy - r}Q${cx + r * .62 + i * 3} ${cy} ${cx + r * .1 + i * 3.4} ${cy + r}`, c2.a, i < 8 ? .5 : 1, 'opacity=".5"')).join(''));
  const star = (x, y, s) => P(poly(range(10, i => { const a = i * Math.PI / 5 - Math.PI / 2, d = i % 2 ? s * .4 : s; return [x + d * Math.cos(a), y + d * Math.sin(a)]; })), c2.a) ;
  const tie = pts => K(line(pts.map(([x, y]) => [cx + x * r, cy + y * r])), c2.accent, 2.2) + pts.map(([x, y], i) => C(cx + x * r, cy + y * r, 9, c2.sky) + star(cx + x * r, cy + y * r, 8 + (i % 3) * 3)).join('');
  b += seed % 2 ? tie([[.36, -.5], [.02, -.66], [-.4, -.42], [-.52, .06], [-.34, .5], [.1, .6], [.42, .4], [.4, .06], [.08, .06]]) : tie([[-.5, .34], [-.2, .02], [-.42, -.36], [.02, -.58], [.4, -.4], [.24, 0], [.52, .3], [.1, .55]]) + tie([[-.2, .02], [.24, 0]]);
  return b + range(26, () => { const a = q() * 6.28, d = Math.sqrt(q()) * r * .92; return star(cx + d * Math.cos(a), cy + d * Math.sin(a), 2.5 + q() * 3); }).join(''); };
export const two = {
  n: 2, name: 'Star Atlas', idea: 'Cut into copper by hand: an old star map with our name in the corner. From PLANNET and CURIO.',
  H: 'IvoryTower-Bold', T: 'SecondEdition-Regular', C: c2, light: '#F3ECD8', inkOn: '#1B2647', dark: '#1B2647', paperOn: '#F3ECD8',
  pal: [['ivory', '#F3ECD8', 'background'], ['navy', '#1B2647', 'text, main'], ['oxblood', '#8C2A2A', 'accent'], ['gold', '#B08A3C', 'support'], ['sky', '#C9D3D6', 'support']],
  say: 'Pick nineteen cards and see how your universe ends.', tool: 'canvas', game: 'Plannet', toolSize: 70, gameSize: 58,
  panel: { bg: '#C9D3D6', text: '#1B2647', C: { ...c2, bg: '#C9D3D6', hole: '#C9D3D6' } },
  logo: p => did('GGSOFT', p), gg: p => did('GG', p, false),
  icon: s => R(0, 0, 160, 160, c2.a) + (s > 40 ? rosette(80, 80, 74, c2.gold, 1, 24, 8) + C(80, 80, 52, c2.a) + C(80, 80, 52, 'none', `stroke="${c2.bg}" stroke-width="2"`) : '') + (s > 40 ? at(47, 47, .66, P(DID.G.d, c2.bg, 'style="fill-rule:nonzero"')) : at(12, 13, 1.36, P(DID.G.d, c2.bg, 'style="fill-rule:nonzero"') + K(DID.G.d, c2.bg, 5))),
  banner: () => {
    let b = R(0, 0, 1500, 500, c2.bg);
    b += range(96, i => { const a = i / 96 * 6.283; return K(`M${f(750 + 200 * Math.cos(a))} ${f(250 + 110 * Math.sin(a))}L${f(750 + 1100 * Math.cos(a))} ${f(250 + 1100 * Math.sin(a))}`, c2.gold, i % 4 ? .7 : 1.6, 'opacity=".55"'); }).join('');
    b += globe(222, 250, 196, 7) + globe(1278, 250, 196, 8);
    b += P('M470 118Q610 40 752 70L742 86Q610 66 470 118Z', c2.accent) + range(9, i => K(`M470 118Q${600 + i * 6} ${30 + i * 8} 752 ${66 + i * 3}`, c2.accent, .9)).join('') + P(poly(range(16, i => { const a = i * Math.PI / 8, d = i % 2 ? 10 : 25; return [762 + d * Math.cos(a), 76 + d * Math.sin(a)]; })), c2.accent);
    b += R(478, 152, 544, 172, c2.bg) + fit(did('GGSOFT', c2), 494, 164, 512, 150);
    b += K('M494 344H1006', c2.a, 3) + K('M494 351H1006', c2.a, 1) + R(518, 366, 464, 78, c2.bg) + T(750, 398, 28, 'Charts for people who get lost', 'IvoryTower-Bold', c2.a, 'text-anchor="middle"') + T(750, 430, 19, 'Games and instruments, engraved MMXXVI', 'SecondEdition-Regular', c2.a, 'text-anchor="middle"');
    return b + K('M12 12H1488V488H12Z', c2.a, 3) + K('M20 20H1480V480H20Z', c2.a, 1);
  },
};

// ================= 3 BREAK IT =================
const c3 = { bg: '#F6C31C', text: '#17130F', main: '#17130F', accent: '#D3281E', white: '#FFF8E3', a: '#17130F' };
const W3 = 33, fatS = sLine(W3, 27, 24);
const FAT = {
  G: { w: 104, d: [vstroke(arc(50, 50, 33.5, 33.5, -42, -352, 60), W3), poly([[48, 43], [101, 43], [99, 74], [48, 74]])] },
  S: { w: 87, d: [vstroke(fatS, W3)] }, O: { w: 102, d: [ringD(50, 50, 50) + ringD(50, 50, 17)] },
  F: { w: 74, d: [poly([[0, 0], [72, 0], [72, 31], [34, 31], [34, 39], [66, 39], [66, 68], [34, 68], [34, 100], [0, 100]])] },
  T: { w: 82, d: [poly([[0, 0], [82, 0], [82, 32], [58, 32], [58, 100], [24, 100], [24, 32], [0, 32]])] },
};
const fat = (word, c) => { let x = 0, b = ''; for (const l of word) { b += at(x, 0, 1, l === 'S' ? K(line(fatS), c, W3, 'stroke-linejoin="round"') : FAT[l].d.map(d => P(d, c, l === 'G' ? 'style="fill-rule:nonzero"' : '')).join('')); x += FAT[l].w + 5; } return { w: x - 5, h: 100, b }; };
// Breaks a drawing into pieces that fly away from the point (x, y).
function shatter(art, x, y, seed, amp = 11, fall = 85, rings = [0, 24, 58, 120, 230, 420], nA = 13) {
  const r = rng(seed), ang = range(nA, i => (i + .15 + r() * .7) / nA * 6.283), jit = rings.map(() => ang.map(() => .82 + r() * .36)); let b = '';
  const pt = (k, i) => [x + Math.cos(ang[i]) * rings[k] * jit[k][i], y + Math.sin(ang[i]) * rings[k] * jit[k][i]];
  for (let k = 0; k < rings.length - 1; k++) for (let i = 0; i < nA; i++) { const j = (i + 1) % nA, last = k === rings.length - 2, q = last ? 3 : 1;
    const cell = [pt(k, i), pt(k, j), pt(k + 1, j), pt(k + 1, i)]; if (last) { cell[2] = [x + Math.cos(ang[j]) * 2200, y + Math.sin(ang[j]) * 2200]; cell[3] = [x + Math.cos(ang[i]) * 2200, y + Math.sin(ang[i]) * 2200]; }
    const cx = cell.reduce((s, p) => s + p[0], 0) / 4, cy = cell.reduce((s, p) => s + p[1], 0) / 4, d = Math.hypot(cx - x, cy - y) || 1, m = amp * Math.exp(-d / fall) + 1.1, u = [(cx - x) / d * m, (cy - y) / d * m], w = (r() - .5) * 16 * Math.exp(-d / fall);
    b += `<g transform="translate(${f(u[0])} ${f(u[1])}) rotate(${f(w)} ${f(cx)} ${f(cy)})">${clip(line(cell, true), art)}</g>`; }
  return b;
}
const chips = (x, y, n, seed, r0, r1, cols, s0 = 3, s1 = 9) => { const r = rng(seed); return range(n, i => { const a = r() * 6.283, d = r0 + (r1 - r0) * r(), s = s0 + r() * (s1 - s0), q = r() * 6; return P(poly(range(3 + (i % 2), k => { const t = q + k * 6.283 / (3 + (i % 2)); return [x + d * Math.cos(a) + s * (.6 + r() * .8) * Math.cos(t), y + d * Math.sin(a) + s * (.6 + r() * .8) * Math.sin(t)]; })), cols[i % cols.length]); }).join(''); };
const breakLogo = (word, p, x, y, seed = 5) => { const o = fat(word, p.a); return { w: o.w + 12, h: 122, b: at(6, 12, 1, shatter(o.b, x, y, seed) + chips(x, y, 9, seed + 1, 52, 74, [p.accent, p.a], 2.5, 5)) }; };
export const three = {
  n: 3, name: 'Break It', idea: 'One swing, right in the middle of the name. Everything comes apart where it was hit, like in BREAK IT and CONSTRUCTOR.',
  H: 'JerseyNumber-Bold', T: 'Northbound-Regular', caps: true, C: c3, light: '#FFF8E3', inkOn: '#17130F', dark: '#17130F', paperOn: '#F6C31C',
  pal: [['warning', '#F6C31C', 'background'], ['tar', '#17130F', 'text, main'], ['hit', '#D3281E', 'accent'], ['chalk', '#FFF8E3', 'support'], ['dust', '#8A6A12', 'support']],
  say: 'Break one of everything and collect the bonus.', tool: 'sculpt', game: 'BREAK IT', ggScale: 1.14, toolSize: 60, gameSize: 62,
  logo: p => breakLogo('GGSOFT', p, 356, 34), gg: p => fat('GG', p.a), panel: { bg: '#FFF8E3', text: '#17130F', C: c3 }, gamePanel: { bg: '#D3281E', text: '#FFF8E3' },
  icon: s => R(0, 0, 160, 160, c3.bg) + (s > 40 ? at(24, 26, 1.1, shatter(fat('G', c3.a).b, 74, 26, 11, 9, 60, [0, 40, 100, 300], 7)) : at(18, 18, 1.24, fat('G', c3.a).b + K('M20 -4L34 26L22 40L40 62L30 104', c3.bg, s > 20 ? 6 : 8))),
  banner: () => {
    const r = rng(22), X = 1080, Y = 222; let b = R(0, 0, 1500, 500, c3.bg);
    b += range(26, i => { const a = i / 26 * 6.283 + r() * .1, w = .035 + r() * .05; return P(line([[X, Y], [X + 1500 * Math.cos(a - w), Y + 1500 * Math.sin(a - w)], [X + 1500 * Math.cos(a + w), Y + 1500 * Math.sin(a + w)]], true), i % 2 ? '#FBD75A' : '#E9B20C'); }).join('');
    const o = fat('GGSOFT', c3.a), s = 1.62, art = at(56, 150, s, o.b);
    b += shatter(art, X - 40, Y, 9, 30, 210, [0, 60, 150, 270, 460, 800], 17);
    b += P(poly(range(28, i => { const a = i * Math.PI / 14, d = i % 2 ? 44 + r() * 12 : 92 + r() * 44; return [X + d * Math.cos(a), Y + d * Math.sin(a)]; })), c3.accent) + P(poly(range(24, i => { const a = i * Math.PI / 12 + .1, d = i % 2 ? 24 + r() * 8 : 52 + r() * 18; return [X + d * Math.cos(a), Y + d * Math.sin(a)]; })), c3.white);
    // the hammer
    const h = R(-15, 40, 30, 520, '#8A4B22', 8) + R(-15, 40, 9, 520, '#B26A34') + R(-17, 330, 34, 230, c3.accent, 8) + range(9, i => R(-17, 350 + i * 22, 34, 5, '#9C1A13')).join('') + P(poly([[-92, -42, 10], [92, -42, 10], [92, 46, 10], [-92, 46, 10]]), '#3B3835') + R(-92, -42, 184, 22, '#6A6560', 8) + R(-104, -34, 22, 72, '#2A2725', 5) + R(82, -34, 22, 72, '#2A2725', 5) + R(-24, -48, 48, 100, '#24211F', 5);
    b += at(X + 118, Y - 62, 1.06, h, -38);
    // things that were on the table
    const bottle = P('M-10 -70H10V-34Q26 -24 26 0V58H-26V0Q-26 -24 -10 -34Z', '#2F7A54') + R(-26, 6, 52, 28, c3.white), melon = P('M-60 0A60 60 0 0 0 60 0Z', '#2F7A54') + P('M-50 0A50 50 0 0 0 50 0Z', c3.accent) + range(5, i => E(-30 + i * 15, 14 + (i % 2) * 14, 3, 5, c3.a)).join('');
    const plate = P('M0 -58A58 58 0 0 1 58 0L20 6L6 -14L-14 -4Z', c3.white) + K('M4 -40A42 42 0 0 1 40 -4', '#3E6FB0', 5);
    b += at(1392, 116, 1, bottle, 62) + at(830, 424, .95, melon, -24) + at(676, 84, 1, plate, -30) + at(1400, 400, .9, plate, 100) + chips(X, Y, 60, 3, 130, 560, [c3.a, c3.white, c3.accent, c3.a], 5, 18);
    return b;
  },
};

// ================= 4 DRAWING OFFICE =================
const c4 = { bg: '#17468C', text: '#F2F6FC', main: '#F2F6FC', a: '#F2F6FC', light: '#A9C6EF', accent: '#FFD166', grid: '#2C5BA3', deep: '#0F3269' };
const BP = {
  G: { w: 100, d: ringG(50, 50, 50, 27, 15, -2, 22, 4) }, S: { w: 86, d: vstroke(sLine(23, 31.5, 18), 23) }, O: { w: 100, d: ringD(50, 50, 50) + ringD(50, 50, 27) },
  F: { w: 72, d: poly([[0, 0], [72, 0], [72, 23], [23, 23, 7], [23, 40, 7], [64, 40], [64, 62], [23, 62, 7], [23, 100], [0, 100]]) },
  T: { w: 82, d: poly([[0, 0], [82, 0], [82, 23], [52.5, 23, 7], [52.5, 100], [29.5, 100], [29.5, 23, 7], [0, 23]]) },
};
const dash = 'stroke-dasharray="14 4 3 4"';
const bpWord = (word, p, marks) => { let x = 0, b = '', m = ''; for (const l of word) { const g = BP[l], G = l === 'G';
  b += at(x, 0, 1, G ? clip(g.d, range(46, i => K(`M${-110 + i * 6.4} 104L${-2 + i * 6.4} -4`, p.a, 2.1)).join('')) + K(g.d, p.a, 3.4) : P(g.d, p.a));
  if (marks && (G || l === 'O')) m += K(`M${x + 50} -13V113M${x - 6} 50H${x + 106}`, G ? p.light : p.light, 1.3, dash); x += g.w + 12; } return { w: x - 12, h: 100, b: b + m }; };
const dim = (x0, x1, y, t, s = 17) => K(`M${x0} ${y - 14}V${y + 8}M${x1} ${y - 14}V${y + 8}M${x0} ${y}H${x1}`, c4.light, 1.5) + P(`M${x0} ${y}l14 -4v8ZM${x1} ${y}l-14 -4v8Z`, c4.light) + (t ? R((x0 + x1) / 2 - t.length * s * .36, y - 12, t.length * s * .72, 24, c4.bg) + T((x0 + x1) / 2, y + 6, s, t, 'FlightDeck-Bold', c4.text, 'text-anchor="middle"') : '');
export const four = {
  n: 4, name: 'Drawing Office', idea: 'Drawn with a compass and a ruler before anything was built. GG is hatched like cut metal. From flie, CONSTRUCTOR and SPAK.',
  H: 'FlightDeck-Bold', T: 'Spreadsheet-Regular', caps: true, C: c4, light: '#F2F6FC', inkOn: '#17468C', dark: '#0F3269', paperOn: '#F2F6FC',
  pal: [['print', '#17468C', 'background'], ['white', '#F2F6FC', 'text, main'], ['pencil', '#A9C6EF', 'support'], ['deep', '#0F3269', 'support'], ['marker', '#FFD166', 'accent']],
  say: 'All dimensions in pixels unless noted. Do not scale this drawing.', tool: 'scapes', game: 'CONSTRUCTOR', ggScale: 1.1, toolSize: 52, gameSize: 46,
  logo: p => { const o = bpWord('GGSOFT', p, true); return { w: o.w + 12, h: 128, b: at(6, 14, 1, o.b) }; }, gg: p => bpWord('GG', p), panel: { bg: '#0F3269', text: '#F2F6FC', C: c4 },
  icon: s => R(0, 0, 160, 160, c4.bg) + (s > 40 ? range(7, i => R(20 * i + 19.5, 0, 1, 160, c4.grid) + R(0, 20 * i + 19.5, 160, 1, c4.grid)).join('') : '') + at(26, 26, 1.08, P(BP.G.d, c4.a)) + (s > 40 ? K('M80 8V152M8 80H152', c4.accent, 2, dash) : ''),
  banner: () => {
    let b = R(0, 0, 1500, 500, c4.bg) + range(75, i => R(i * 20, 0, 1, 500, c4.grid, 0, i % 5 ? 'opacity=".45"' : '')).join('') + range(25, i => R(0, i * 20, 1500, 1, c4.grid, 0, i % 5 ? 'opacity=".45"' : '')).join('');
    b += K('M16 16H1484V484H16Z', c4.a, 3) + K('M36 36H1464V464H36Z', c4.a, 1.5) + range(8, i => T(125 + i * 178, 32, 14, i + 1, 'FlightDeck-Bold', c4.a) + (i < 5 ? T(20, 92 + i * 86, 14, 'ABCDE'[i], 'FlightDeck-Bold', c4.a) : '')).join('');
    const o = bpWord('GGSOFT', c4, true), s = 1.2; b += at(78, 142, s, o.b) + [0, 1].map(i => C(78 + (50 + i * 112) * s, 142 + 50 * s, 62 * s, 'none', `stroke="${c4.light}" stroke-width="1" stroke-dasharray="3 5"`)).join('');
    b += dim(78, 78 + 212 * s, 108, '2 PEOPLE') + dim(78 + 224 * s, 78 + o.w * s, 108, '0 LIBRARIES') + K(`M${78 + 260 * s} ${142 + 50 * s}L520 372H600`, c4.accent, 2) + T(608, 378, 18, 'SOLID, NOT HOLLOW', 'FlightDeck-Bold', c4.accent);
    b += T(78, 372, 18, 'SECTION G-G', 'FlightDeck-Bold', c4.a) + K('M78 380H232', c4.a, 2);
    // an aircraft in three views
    const L = (d, w = 2.2) => K(d, c4.a, w, 'stroke-linejoin="round"');
    const top = P('M-150 0Q-150 -20 -110 -22L60 -14L150 -5V5L60 14L-110 22Q-150 20 -150 0Z', c4.bg) + P('M-84 -20L-66 -168Q-64 -178 -52 -178H-24Q-12 -178 -12 -168L-10 -18V18L-12 168Q-12 178 -24 178H-52Q-64 178 -66 168L-84 20Z', c4.deep) + L('M-84 -20L-66 -168Q-64 -178 -52 -178H-24Q-12 -178 -12 -168L-10 -18M-84 20L-66 168Q-64 178 -52 178H-24Q-12 178 -12 168L-10 18') + L('M-28 -176V-60M-28 60V176M-150 0Q-150 -20 -110 -22L60 -14L150 -5V5L60 14L-110 22Q-150 20 -150 0Z') + L('M110 -9L122 -58H146L148 -5M110 9L122 58H146L148 5') + L('M-58 -14Q-20 -18 0 -10V10Q-20 18 -58 14Z') + L('M-152 -50V50', 5) + K('M-190 0H180M-44 -196V196', c4.light, 1.2, dash);
    const side = P('M-150 0Q-150 -20 -110 -22L-60 -24Q-40 -46 -8 -40L20 -20L110 -12L126 -52H150V4L-60 24Q-150 24 -150 0Z', c4.deep) + L('M-150 0Q-150 -20 -110 -22L-60 -24Q-40 -46 -8 -40L20 -20L110 -12L126 -52H150V4L-60 24Q-150 24 -150 0ZM-58 -23Q-40 -20 18 -20M-84 6H-6M-70 24L-82 50M-60 24L-76 50') + C(-80, 56, 14, c4.bg) + C(-80, 56, 14, 'none', `stroke="${c4.a}" stroke-width="2.4"`) + L('M-152 -50V50', 5) + K('M-190 0H180', c4.light, 1.2, dash);
    b += at(1000, 250, 1, top) + at(1300, 150, .8, side);
    b += K('M1196 292H1464V464M1196 292V464M1196 336H1464M1196 380H1464M1196 424H1464M1330 380V464', c4.a, 1.6) + R(1197, 293, 266, 42, c4.a) + T(1210, 322, 22, 'GGSOFT', 'FlightDeck-Bold', c4.bg) + T(1210, 366, 19, 'ONE FILE. RUNS OFFLINE.', 'Spreadsheet-Regular', c4.a) + T(1210, 410, 18, 'SCALE 1:1', 'Spreadsheet-Regular', c4.a) + T(1342, 410, 18, 'SHEET 1 / 1', 'Spreadsheet-Regular', c4.a) + T(1210, 452, 18, 'DRAWN: GG', 'Spreadsheet-Regular', c4.a) + T(1342, 452, 18, 'CHECKED: GG', 'Spreadsheet-Regular', c4.a);
    return b;
  },
};
