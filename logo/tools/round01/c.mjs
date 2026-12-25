// Concepts 9 to 12: Lantern, Three Rails, Big Box, One Line
import { f, R, C, E, P, K, T, at, fit, poly, box, ringD, arc, line, clip, grad, radial, shadow, rng, range, mix } from '../lib.mjs';

// ================= 9 LANTERN =================
const c9 = { bg: '#1A1220', text: '#FBE6BC', main: '#F4B254', accent: '#A8322B', plum: '#4B2F4E', deep: '#2A1C30', a: '#F4B254', back: '#A8322B' };
const CUT = {
  G: [[30, 2], [70, 0], [94, 16], [90, 38], [66, 36], [58, 26], [38, 28], [28, 44], [30, 66], [44, 76], [62, 74], [66, 64], [50, 62], [52, 44], [97, 46], [92, 88], [66, 100], [28, 97], [4, 76], [0, 34]],
  g: [[26, 4], [60, -2], [92, 10], [95, 34], [70, 38], [62, 24], [42, 25], [27, 40], [27, 62], [42, 78], [60, 76], [69, 66], [52, 66], [48, 47], [98, 44], [96, 84], [72, 98], [34, 101], [6, 84], [2, 28]],
  S: [[24, 4], [72, 0], [84, 10], [80, 32], [44, 28], [32, 34], [36, 42], [70, 46], [88, 60], [84, 88], [58, 100], [8, 97], [4, 72], [48, 76], [58, 70], [52, 62], [20, 58], [2, 40], [4, 18]],
  O: [[28, 3], [66, 0], [94, 22], [97, 66], [72, 98], [30, 100], [3, 74], [0, 28]], o: [[38, 30], [58, 27], [68, 42], [66, 64], [54, 74], [36, 70], [29, 54]],
  F: [[2, 2], [80, 0], [76, 28], [34, 29], [33, 42], [66, 40], [68, 62], [34, 64], [36, 100], [4, 98]], T: [[0, 3], [88, 0], [86, 27], [60, 28], [63, 99], [30, 101], [32, 29], [2, 31]],
};
const cutW = { G: 98, g: 98, S: 88, O: 97, F: 78, T: 88 }, cutD = l => poly(CUT[l]) + (l === 'O' ? poly(CUT.o) : '');
const TILT = [[-3, 0], [2.5, 3], [-2, -2], [3, 2], [-2.5, -1], [2, 3]];
function paper(word, p) { // each letter sits on a bigger red sheet, lit from below
  const g = grad([[0, '#E08A35'], [.45, '#F4B254'], [1, '#FFEBBD']]), sh = shadow(0, 3, 2.5, '#000', .55); let x = 10, b = p.mono ? '' : g.d + sh.d, back = '', front = '';
  [...word].forEach((l, i) => { const [r, dy] = TILT[i % 6], d = cutD(l), t = `<g transform="translate(${f(x)} ${10 + dy}) rotate(${r} 48 50)">`;
    if (!p.mono) back += t + P(d, p.back, `stroke="${p.back}" stroke-width="15" stroke-linejoin="bevel"`) + '</g>'; front += t + P(d, p.mono ? p.a : g.u) + '</g>'; x += cutW[l] + 15; });
  return { w: x - 5, h: 124, b: b + (p.mono ? front : `<g ${sh.u}>${back}</g><g ${sh.u}>${front}</g>`) }; }
const lanternD = poly([[50, 0], [84, 10], [104, 40], [98, 78], [70, 112], [62, 124], [38, 124], [30, 112], [2, 78], [-4, 40], [16, 10]]);
export const nine = {
  n: 9, name: 'Lantern', idea: 'Cut out with scissors, with one lamp behind the paper. From GRIM TROOP and AJAR.',
  H: 'Tangram-Bold', T: 'MiddleName-Regular', numFont: 'MiddleName-Regular', caps: true, C: c9, light: '#FBE6BC', inkOn: '#1A1220', dark: '#2A1C30', paperOn: '#FBE6BC',
  pal: [['night', '#1A1220', 'background'], ['candle', '#FBE6BC', 'text'], ['lamp', '#F4B254', 'main'], ['ember', '#A8322B', 'accent'], ['dusk', '#4B2F4E', 'support'], ['shade', '#2A1C30', 'support']],
  say: 'Something out there is popping the lanterns one by one.', tool: 'texture', game: 'GRIM TROOP', toolSize: 56, gameSize: 58,
  panel: { bg: '#2A1C30', text: '#FBE6BC', C: c9 }, logo: p => paper('GgSOFT', p), gg: p => { const o = paper('Gg', p); return { w: o.w, h: 112, b: at(0, -4, 1, o.b) }; }, ggScale: 1.18, ggDrop: -4,
  icon: s => { const g = radial([[0, '#FFF0C8'], [.55, '#F6B857'], [1, '#D9772E']]), h = radial([[0, '#C2502F', .9], [1, '#1A1220', 0]]); return R(0, 0, 160, 160, c9.bg) + g.d + h.d + (s > 40 ? C(80, 80, 96, h.u) + at(26, 12, 1.08, P(lanternD, g.u) + P(poly([[36, 128], [64, 128], [60, 138], [40, 138]]), c9.accent)) + at(45, 40, .7, P(cutD('G'), c9.bg)) : at(6, 4, 1.48, P(poly([[50, 0], [84, 6], [102, 34], [100, 72], [76, 104], [24, 104], [0, 72], [-2, 34], [16, 6]]), '#F6B857')) + at(30, 26, 1.02, P(cutD('G'), c9.bg))); },
  banner: () => {
    const r = rng(31), glow = radial([[0, '#FFF1CC'], [.22, '#FBCB78'], [.5, '#E1843A'], [.78, '#A23E30'], [1, '#5A2540']]), sh = shadow(0, -5, 7, '#12060F', .6), sd = shadow(0, 5, 5, '#12060F', .6);
    let b = glow.d + sh.d + sd.d + R(0, 0, 1500, 500, '#5A2540') + E(750, 300, 860, 430, glow.u);
    const pine = (x, y, h) => { const w = h * .3; let d = [[x, y - h]]; for (let i = 1; i <= 4; i++) d.push([x + w * i / 4 + r() * 4, y - h + h * i / 4.6], [x + w * i / 4 * .5, y - h + h * i / 4.6 - 4 + r() * 5]); d.push([x + w * .14, y - h * .12], [x + w * .14, y + 40], [x - w * .14, y + 40], [x - w * .14, y - h * .12]); for (let i = 4; i >= 1; i--) d.push([x - w * i / 4 * .5, y - h + h * i / 4.6 - 4 + r() * 5], [x - w * i / 4 - r() * 4, y - h + h * i / 4.6]); return poly(d); };
    const bare = (x, y, h, m) => { const q = (a, b) => [x + m * a * h, y - b * h]; return poly([q(-.05, -.3), q(-.035, .3), q(-.06, .5), q(-.2, .66), q(-.24, .84), q(-.17, .7), q(-.06, .6), q(-.04, .74), q(-.1, .98), q(-.02, .8), q(.02, .62), q(.1, .78), q(.09, .94), q(.14, .8), q(.24, .88), q(.13, .72), q(.04, .5), q(.12, .44), q(.26, .5), q(.13, .38), q(.04, .36), q(.06, -.3)]); };
    const layer = (y, c, trees) => { const pts = [[-20, 540]]; for (let x = -20; x <= 1540; x += 78) pts.push([x + r() * 20, y + (r() - .5) * 26 + Math.abs(x - 750) * -.09]); pts.push([1540, 540]); return `<g ${sh.u}>${P(poly(pts), c)}${trees.map(d => P(d, c)).join('')}</g>`; };
    const lantern = (x, y, s, eye, rot = 0) => at(x, y, s, `<g ${sd.u}>${P(lanternD, eye === 2 ? '#C94C33' : '#F7BE63')}</g>` + P(poly([[36, 128], [64, 128], [60, 138], [40, 138]]), c9.bg) + K('M40 124L38 130M60 124L62 130', c9.bg, 2) + P(poly([[18, 46], [42, 54], [40, 62], [22, 56]]) + poly([[82, 46], [58, 54], [60, 62], [78, 56]]) + (eye ? poly([[28, 82], [38, 78], [44, 86], [50, 79], [56, 86], [62, 78], [72, 82], [62, 94], [56, 89], [50, 96], [44, 89], [38, 94]]) : poly([[38, 84], [62, 82], [60, 88], [40, 90]])), c9.bg), rot);
    b += layer(330, '#C4622F', [120, 230, 330, 1120, 1240, 1400, 1330].map(x => pine(x, 300 - Math.abs(x - 750) * .06, 90 + r() * 60)));
    b += lantern(196, 66, .74, 1, -6) + lantern(1376, 40, .62, 0, 8);
    b += layer(390, '#8C3830', [40, 170, 290, 1190, 1300, 1450].map(x => pine(x, 350 - Math.abs(x - 750) * .06, 170 + r() * 70)));
    const L = paper('GgSOFT', { ...c9, back: '#7A1F22' }); b += at(400, 150, 700 / L.w, L.b);
    b += lantern(1178, 92, 1.05, 2, 5) + lantern(338, 30, .5, 0, 4);
    b += layer(440, '#4E2238', [[90, 380, 1], [1420, 400, -1]].map(([x, h, m]) => bare(x, 440, h, m)).concat([240, 1262].map(x => pine(x, 400, 130))));
    return b + layer(486, '#1A1220', [bare(-6, 480, 520, 1), bare(1510, 480, 540, -1), pine(330, 480, 90), pine(395, 480, 60), pine(1150, 480, 84), pine(1090, 480, 54)]) + range(14, i => P(poly([[300 + i * 66, 500], [306 + i * 66 + r() * 8, 462 - r() * 14], [316 + i * 66, 500]]), '#1A1220')).join('');
  },
};

// ================= 10 THREE RAILS =================
const c10 = { bg: '#E8E3D3', text: '#1D1C1A', main: '#B3321F', ochre: '#C98A1B', blue: '#1E4A78', green: '#1F5A4C', a: '#1D1C1A', gg: '#B3321F' };
const nest = (d, c, bg, ws, cap = 'square') => ws.map((w, n) => n % 2 ? `<g stroke-linecap="${cap}">${K(d, bg, w, 'stroke-miterlimit="6"')}</g>` : K(d, c, w, 'stroke-miterlimit="6"')).join('');
const Gr = x => `M${x + 87.5} 30V12.5H${x + 12.5}V87.5H${x + 87.5}V53H${x + 48}`;
const V = 27, H = 21, q = 8, m0 = 39.5, m1 = 60.5;
const SOFT10 = poly([[0, 0], [90, 0], [90, H], [V, H, q], [V, m0, q], [90, m0], [90, 100], [0, 100], [0, 79], [63, 79, q], [63, m1, q], [0, m1]]) + poly(box(0, 0, 98, 100), 98) + poly([[V, H, q], [V, 79, q], [71, 79, q], [71, H, q]], 98) + poly([[0, 0], [84, 0], [84, H], [V, H, q], [V, m0, q], [76, m0], [76, m1], [V, m1, q], [V, 100], [0, 100]], 204) + poly([[0, 0], [92, 0], [92, H], [59.5, H, q], [59.5, 100], [32.5, 100], [32.5, H], [0, H]], 296);
const rails = p => ({ w: 604, h: 100, b: nest(Gr(0) + Gr(108), p.gg, p.bg, [25, 15, 5]) + at(216, 0, 1, P(SOFT10, p.a)) });
export const ten = {
  n: 10, name: 'Three Rails', idea: 'The mail order catalog of a company that has been around since 1974. Three rails draw everything. From ggtracker and flie.',
  H: 'CornerOffice-Bold', T: 'CornerOffice-Regular', C: c10, light: '#E8E3D3', inkOn: '#1D1C1A', dark: '#1D1C1A', paperOn: '#E8E3D3',
  pal: [['paper', '#E8E3D3', 'background'], ['ink', '#1D1C1A', 'text'], ['red', '#B3321F', 'main'], ['ochre', '#C98A1B', 'accent'], ['blue', '#1E4A78', 'support'], ['green', '#1F5A4C', 'support']],
  say: 'Order by number. Delivery takes as long as the download.', tool: 'tracker', game: 'FLIE', toolSize: 60, gameSize: 62,
  logo: rails, gg: p => ({ w: 208, h: 100, b: nest(Gr(0) + Gr(108), p.gg, p.bg, [25, 15, 5]) }), panel: { bg: '#1E4A78', text: '#E8E3D3', C: { ...c10, bg: '#1E4A78', gg: '#E0A53A' } },
  icon: () => R(0, 0, 160, 160, c10.main) + at(25, 25, 1.1, nest(Gr(0), c10.bg, c10.main, [25, 9])),
  banner: () => {
    let b = R(0, 0, 1500, 500, c10.bg); const W = [54, 32.4, 10.8];
    const tile = (i, j, bg, c, d, more = '') => `<svg x="${750 + i * 250}" y="${j * 250}" width="250.5" height="250.5" viewBox="0 0 250 250">${R(0, 0, 250, 250, bg)}${nest(d, c, bg, W, 'butt')}${more}</svg>`;
    b += tile(0, 0, c10.main, c10.bg, 'M125 74L203 184H47Z', R(110, 211, 6, 39, c10.bg) + R(122, 211, 6, 39, c10.bg) + R(134, 211, 6, 39, c10.bg));
    b += tile(1, 0, c10.ochre, c10.a, ringD(125, 125, 78), C(125, 125, 22, c10.a) + C(125, 125, 6, c10.ochre));
    b += tile(2, 0, c10.blue, c10.bg, 'M-30 170C40 170 40 80 95 80S150 170 205 170S240 140 280 120');
    b += tile(0, 1, c10.green, c10.ochre, 'M52 52H198V198H52Z', C(125, 125, 19, c10.ochre) + C(125, 125, 7, c10.green));
    b += tile(1, 1, c10.bg, c10.main, 'M57 250V116L125 56L193 116V250');
    b += tile(2, 1, c10.a, c10.ochre, 'M-30 66H125V184H280');
    b += at(62, 162, 1.04, rails(c10).b) + R(62, 60, 628, 5, c10.a) + T(62, 104, 27, 'Catalog No. 10', 'CornerOffice-Bold', c10.a) + T(690, 104, 27, '2026', 'CornerOffice-Bold', c10.a, 'text-anchor="end"');
    return b + R(62, 330, 628, 5, c10.a) + T(62, 374, 25, 'Tools for drawing, carving and noise', 'CornerOffice-Bold', c10.a) + T(62, 408, 22, 'Games for the rest of the evening', 'CornerOffice-Regular', c10.a) + [c10.main, c10.ochre, c10.blue].map((c, i) => R(62, 440 + i * 14, 628, 7, c)).join('');
  },
};

// ================= 11 BIG BOX =================
const c11 = { bg: '#40277A', text: '#FFFFFF', main: '#FFCE33', coral: '#F2503B', mint: '#79DBC4', deep: '#26144F', gg: '#40277A', a: '#FFFFFF' };
const CH = { G: [[0, 0, 18], [88, 0, 18], [88, 35], [59, 35], [59, 24], [29, 24], [29, 76], [59, 76], [59, 65], [45, 65], [45, 45], [88, 45], [88, 100, 18], [0, 100, 18]], S: [[0, 0, 18], [82, 0], [82, 24], [29, 24], [29, 39], [82, 39, 18], [82, 100, 18], [0, 100], [0, 76], [53, 76], [53, 61], [0, 61, 18]], F: [[0, 0], [78, 0], [78, 24], [29, 24], [29, 39], [70, 39], [70, 62], [29, 62], [29, 100], [0, 100]], T: [[0, 0], [86, 0], [86, 24], [57.5, 24], [57.5, 100], [28.5, 100], [28.5, 24], [0, 24]] };
const chW = { G: 88, S: 82, O: 90, F: 78, T: 86 }, chD = (l, x) => l === 'O' ? poly(box(0, 0, 90, 100, 18), x, 0, 1, true) + poly(box(29, 24, 32, 52), x) : poly(CH[l], x, 0, 1, true);
const chunk = word => { let x = 0, d = ''; for (const l of word) { d += chD(l, x); x += chW[l] + 8; } return { d, w: x - 8 }; };
const skew = (x, y, k, b) => `<g transform="matrix(1 ${k} 0 1 ${f(x)} ${f(y)})">${b}</g>`;
const boxLogo = p => { const g = chunk('GG'), s = chunk('SOFT'), m = 26, a = g.w + 2 * m, w = s.w + 2 * m, k = .15, kr = .115, h = 100 + 2 * m, top = 28, y = top + a * 0;
  const cy = top + a * k, ry = cy - w * kr, by = top + ry - cy, o = by < 0 ? -by : 0; let b = '';
  if (!p.mono) b += P(line([[0, top], [a, cy], [a + w, ry], [w, by]], true), c11.mint) + P(line([[w * .42, top + (by - top) * .42 + 0], [w * .42 + a, cy + (ry - cy) * .42], [w * .58 + a, cy + (ry - cy) * .58], [w * .58, top + (by - top) * .58]], true), '#A9EBDB');
  b += skew(0, top, k, p.mono ? R(0, 0, a - 3, h, p.a) + at(m, m, 1, P(g.d, p.bg)) : R(0, 0, a + .4, h, p.main) + at(m + 5, m + 5, 1, P(g.d, '#E09A12')) + at(m, m, 1, P(g.d, p.gg)));
  b += skew(a, cy, -kr, p.mono ? K(`M4 3H${w - 3}V${h - 3}H4Z`, p.a, 6) + at(m, m, 1, P(s.d, p.a)) : R(0, 0, w, h, p.coral) + at(m + 5, m + 5, 1, P(s.d, '#A82A1C')) + at(m, m, 1, P(s.d, p.a)));
  if (p.mono) { const m0 = Math.min(top, ry); return { w: a + w, h: cy + h - m0, b: at(0, -m0, 1, b) }; }
  return { w: a + w, h: cy + h + o, b: at(0, o, 1, b) }; };
export const eleven = {
  n: 11, name: 'Big Box', idea: 'A cardboard box twice the size of what is in it, on a shop shelf in 1995. From ggpaint, ggtext and cards.',
  H: 'Megacorp-Bold', T: 'StationClock-Regular', caps: true, C: c11, light: '#FFFFFF', inkOn: '#40277A', dark: '#26144F', paperOn: '#FFFFFF',
  pal: [['shelf', '#40277A', 'background'], ['white', '#FFFFFF', 'text'], ['yellow', '#FFCE33', 'main'], ['coral', '#F2503B', 'accent'], ['mint', '#79DBC4', 'support'], ['deep', '#26144F', 'support']],
  say: 'Needs 4 MB of memory, a mouse and a free weekend.', tool: 'paint', game: 'HEARTWOOD', toolSize: 60, gameSize: 42,
  panel: { bg: '#26144F', text: '#FFFFFF', C: { ...c11, gg: '#FFCE33' } }, gamePanel: { bg: '#FFCE33', text: '#26144F' },
  logo: boxLogo, gg: p => { const g = chunk('GG'); return { w: g.w, h: 100, b: P(g.d, p.gg) }; },
  icon: s => { const G = chunk('G').d; return R(0, 0, 160, 160, c11.bg) + (s > 20 ? P(line([[14, 34], [44, 42], [148, 26], [118, 18]], true), c11.mint) + skew(14, 34, .267, R(0, 0, 30.4, 100, '#D99A14')) + skew(44, 42, -.154, R(0, 0, 104, 100, c11.main) + at(16, 13, .82, P(G, s > 40 ? '#E09A12' : 'none', 'transform="translate(5 5)"') + P(G, c11.bg))) : P('M8 24L40 34V152L8 134Z', '#D99A14') + R(40, 20, 112, 132, c11.main) + at(51, 38, 1.03, P(G, c11.bg))); },
  banner: () => {
    let b = R(0, 0, 1500, 500, c11.bg) + range(38, i => range(8, j => C(20 + i * 40, 18 + j * 40, 3.4, c11.deep)).join('')).join('') + R(0, 418, 1500, 82, '#E9E4F5') + R(0, 418, 1500, 10, '#FFFFFF') + R(0, 488, 1500, 12, '#B9AEDB');
    const F = 'Megacorp-Bold';
    const bx = (x, w, h, c, t, tc, art, sz) => { const y = 418 - h, d = 26; return P(`M${x - d} ${y + 14}L${x} ${y}V418L${x - d} 404Z`, mix(c, '#000000', .35)) + `<svg x="${x}" y="${y}" width="${w}" height="${h}" viewBox="0 0 ${w} ${h}">${R(0, 0, w, h, c)}${art}${T(w / 2, 40, sz || 26, t, F, tc, 'text-anchor="middle"')}${R(0, h - 26, w, 26, mix(c, '#000000', .25))}${at(10, h - 20, .14, P(chunk('GG').d, '#fff'))}</svg>` + R(x + w / 2 - 34, 436, 68, 34, c11.main) + T(x + w / 2, 460, 19, '$' + (10 + w % 17) + '.95', 'StationClock-Regular', c11.deep, 'text-anchor="middle"'); };
    const splat = [['#FFCE33', 46, 130, 30], ['#F2503B', 100, 150, 38], ['#79DBC4', 74, 200, 34], ['#FFFFFF', 124, 214, 20]].map(([c, x, y, r]) => C(x, y, r, c) + C(x + r, y - r, r * .3, c) + C(x - r * 1.1, y + r * .7, r * .22, c)).join('');
    const rings = C(84, 164, 66, '#7A4A22') + range(6, i => C(84 - i, 164 + i * .7, 58 - i * 9.4, i % 2 ? '#C98F52' : '#E9C48D')).join('') + R(82, 98, 5, 66, '#7A4A22');
    const wave = range(11, i => { const h = 22 + 78 * Math.abs(Math.sin(i * 1.1 + .5)); return R(16 + i * 12, 170 - h / 2, 8, h, i % 3 ? '#79DBC4' : '#FFCE33'); }).join('');
    const shell = K(line(range(150, i => { const a = i * .13, r = 3 + i * .44; return [80 + r * Math.cos(a), 168 + r * Math.sin(a)]; })), '#40277A', 11, 'stroke-linecap="round"') + range(24, i => { const a = i * .26, r = 60 - i * .1; return ''; }).join('');
    const blob = P('M30 180C20 130 60 110 84 130C110 100 150 130 140 170C150 210 110 226 86 208C60 230 34 214 30 180Z', '#DDE6EF') + P('M46 166C50 146 70 142 82 150C74 158 60 160 52 176Z', '#fff') + C(130, 108, 11, '#DDE6EF') + P('M40 192C70 206 100 190 134 178C136 204 108 214 86 200C64 220 46 210 40 192Z', '#7E8EA4');
    const crack = R(28, 90, 110, 130, '#FFF') + K('M84 150L30 96M84 150L136 104M84 150L130 214M84 150L40 210M84 150L86 92M84 150L138 156M84 150L28 156M66 132L88 118L112 126L118 152L108 178L86 184L62 176L58 152Z', '#F2503B', 4.5);
    const text = range(8, i => R(24, 78 + i * 17, [112, 96, 118, 60, 104, 118, 84, 40][i], 7, i === 3 ? '#F2503B' : '#40277A')).join('');
    b += bx(66, 166, 288, '#2E6BD6', 'PAINT', '#fff', splat) + bx(264, 150, 252, '#1E7A5C', 'WOOD', '#fff', at(-9, -12, 1, rings), 22) + bx(446, 156, 306, '#26144F', 'TRACKER', '#fff', at(4, 10, 1, wave), 17) + bx(990, 150, 280, '#F2503B', 'BREAK IT', '#fff', at(-8, 0, 1, crack), 16) + bx(1172, 150, 306, '#F6C2D2', 'CURIO', '#40277A', at(-5, 8, 1, shell), 23) + bx(1354, 136, 262, '#151A24', 'LIQUID', '#fff', at(-14, 0, 1, blob), 17);
    const L = boxLogo(c11), s = 340 / L.w; const G = chunk('GG'), S = chunk('SOFT');
    // the big one in the middle, front face on
    b += P('M622 76L656 58V418L622 400Z', '#C98C10') + R(656, 58, 296, 360, c11.main) + at(690, 92, 228 / G.w, P(G.d, '#E09A12', 'transform="translate(5 5)"') + P(G.d, c11.bg)) + R(656, 238, 296, 98, c11.coral) + at(680, 253, 248 / S.w, P(S.d, '#A82A1C', 'transform="translate(5 5)"') + P(S.d, '#fff')) + T(804, 374, 20, 'GAMES AND TOOLS', 'StationClock-Regular', c11.deep, 'text-anchor="middle"') + T(804, 400, 17, '1 disk. Really.', 'StationClock-Regular', c11.deep, 'text-anchor="middle"') + P(poly(range(28, i => { const a = i * Math.PI / 14, d = i % 2 ? 42 : 54; return [944 + d * Math.cos(a), 74 + d * Math.sin(a)]; })), c11.mint) + at(944, 74, 1, T(0, 7, 18, 'NEW', F, c11.deep, 'text-anchor="middle"'), 12);
    return b + R(770, 436, 68, 34, c11.main) + T(804, 460, 19, '$39.95', 'StationClock-Regular', c11.deep, 'text-anchor="middle"');
  },
};

// ================= 12 ONE LINE =================
const c12 = { bg: '#0B2224', text: '#D9F5EA', main: '#7DF0C2', amber: '#FFB84D', grid: '#17393B', deep: '#071617', a: '#7DF0C2' };
// Handwriting without lifting the pen. x-height 40 to 100, up to -6, down to 148.
const pen = { g: x => `C${x + 12} 74 ${x + 30} 40 ${x + 46} 46C${x + 26} 34 ${x + 4} 50 ${x + 5} 74C${x + 6} 104 ${x + 38} 106 ${x + 46} 46C${x + 45} 80 ${x + 48} 116 ${x + 42} 132C${x + 36} 150 ${x + 12} 150 ${x + 13} 133C${x + 14} 118 ${x + 48} 108 ${x + 66} 84`,
  s: x => `C${x + 12} 68 ${x + 24} 52 ${x + 27} 36C${x + 30} 58 ${x + 50} 66 ${x + 46} 86C${x + 42} 104 ${x + 18} 104 ${x + 8} 94C${x + 26} 106 ${x + 50} 100 ${x + 64} 76`,
  o: x => `C${x + 10} 56 ${x + 20} 42 ${x + 34} 41C${x + 2} 38 ${x - 2} 100 ${x + 28} 100C${x + 58} 100 ${x + 58} 44 ${x + 34} 41C${x + 40} 56 ${x + 54} 60 ${x + 68} 54`,
  f: x => `C${x + 34} 40 ${x + 44} -8 ${x + 28} -8C${x + 14} -8 ${x + 16} 40 ${x + 15} 76C${x + 14} 118 ${x + 12} 148 ${x + 22} 148C${x + 34} 148 ${x + 32} 104 ${x + 18} 96C${x + 30} 98 ${x + 42} 90 ${x + 52} 74`,
  t: x => `C${x + 12} 52 ${x + 20} 24 ${x + 22} 4C${x + 20} 40 ${x + 14} 66 ${x + 16} 84C${x + 18} 104 ${x + 36} 100 ${x + 50} 84` };
const adv = { g: 66, s: 64, o: 68, f: 52, t: 50 }, startY = { g: 84, s: 84, o: 76, f: 54, t: 74 };
const script = (word, x = 0) => { let d = ''; for (const l of word) { d += pen[l](x); x += adv[l]; } return { d, x }; };
const LW = 8.5, round = 'stroke-linecap="round" stroke-linejoin="round"';
const oneLine = p => { const s = script('ggsoft', 44), bar = `M${s.x - 96} 48H${s.x - 6}`, d = `M4 92H20C32 92 38 90 44 84${s.d}C${s.x + 8} 74 ${s.x + 16} 92 ${s.x + 30} 92H${s.x + 50}`; return { w: s.x + 56, h: 172, b: at(0, 14, 1, K(d, p.a, LW, round) + K(bar, p.mono ? p.a : p.amber, LW, round)) }; };
export const twelve = {
  n: 12, name: 'One Line', idea: 'The beam of an oscilloscope signs our name without lifting the pen. From gginstruments, ggtracker and caustica.',
  H: 'DearFriend-Bold', T: 'Telemetry-Regular', C: c12, light: '#D9F5EA', inkOn: '#0B2224', dark: '#071617', paperOn: '#D9F5EA',
  pal: [['tube', '#0B2224', 'background'], ['pale', '#D9F5EA', 'text'], ['beam', '#7DF0C2', 'main'], ['trigger', '#FFB84D', 'accent'], ['grid', '#17393B', 'support'], ['case', '#071617', 'support']],
  say: 'Pluck the string and watch it settle.', tool: 'instruments', game: 'Caustica', toolSize: 52, gameSize: 60,
  logo: oneLine, gg: p => { const s = script('gg', 8); return { w: s.x - 2, h: 110, b: K(`M6 86${s.d}`, p.a, 9, round) }; }, ggScale: 1.05, ggGap: -2, panel: { bg: '#071617', text: '#D9F5EA', C: c12 },
  icon: s => R(0, 0, 160, 160, c12.deep) + R(9, 9, 142, 142, c12.bg, 26) + (s > 40 ? range(6, i => R(29 + i * 20, 9, 1, 142, c12.grid) + R(9, 29 + i * 20, 142, 1, c12.grid)).join('') + at(40, -8, 1, K(`M-31 88H-14C-6 88 -2 88 2 82${pen.g(4)}C76 74 88 88 96 88H111`, c12.a, 8, round)) : at(34, -34, 1.28, K('M46 46C26 34 4 50 5 74C6 104 38 106 46 46C45 80 48 116 42 126C36 142 14 142 8 130', c12.a, s > 20 ? 14 : 17, round))),
  banner: () => {
    const g = radial([[0, '#12383A'], [1, '#081B1C']]); let b = g.d + R(0, 0, 1500, 500, g.u) + range(31, i => R(i * 50, 0, 1, 500, '#1E4A4B')).join('') + range(11, i => R(0, i * 50, 1500, 1, '#1E4A4B')).join('') + range(151, i => R(i * 10, 246, 1, 8, '#2C6163')).join('') + range(51, i => R(746, i * 10, 8, 1, '#2C6163')).join('');
    const Y = 330, s = 1.12, X = 470; // the beam runs left to right through everything
    let d = `M-20 ${Y}H30`; for (let x = 30; x <= 190; x += 2) { const t = (x - 30) / 160; d += `L${x} ${f(Y - Math.sin(t * 44) * 96 * Math.sin(Math.PI * t) ** 1.4)}`; }
    d += `L214 ${Y}H236V${Y - 26}H204L240 ${Y - 84}H218L248 ${Y - 138}H230L260 ${Y - 196}L290 ${Y - 138}H272L302 ${Y - 84}H280L316 ${Y - 26}H284V${Y}H${340}`;
    const sc = script('ggsoft', 0), map = str => str.replace(/([\d.-]+) ([\d.-]+)/g, (_, a, c) => `${f(X - 60 + a * s * 1.1)} ${f(Y - 112 * s + (c - -8) * s)}`);
    const x1 = X - 60 + sc.x * s * 1.1; d += `H372C392 ${Y} 398 ${Y - 6} 410 ${Y - 18}` + map(sc.d) + `C${x1 + 14} ${Y - 30} ${x1 + 26} ${Y} ${x1 + 44} ${Y}`;
    // a car, a spring, a door left open, and off the screen
    const a = x1 + 60; d += `H${a}V${Y - 34}Q${a} ${Y - 42} ${a + 10} ${Y - 44}L${a + 34} ${Y - 48}L${a + 58} ${Y - 80}H${a + 112}L${a + 140} ${Y - 48}L${a + 172} ${Y - 40}Q${a + 180} ${Y - 38} ${a + 180} ${Y - 28}V${Y - 8}H${a + 164}A20 20 0 1 0 ${a + 124} ${Y - 8}H${a + 62}A20 20 0 1 0 ${a + 22} ${Y - 8}`;
    const car = d; d = `M${a + 180} ${Y}`; let e = `M${a + 180} ${Y - 14}V${Y}H${a + 206}`;
    e += `V${Y - 150}H${a + 268}V${Y}L${a + 232} ${Y + 26}V${Y - 128}L${a + 268} ${Y - 150}M${a + 268} ${Y}H${a + 290}`; for (let i = 0; i <= 120; i++) { const t = i / 120; e += `L${f(a + 290 + t * 130 + 20 * Math.sin(t * 38))} ${f(Y - 26 + 26 * Math.cos(t * 38))}`; } e += `L${a + 440} ${Y}H1520`;
    const bar = `M${f(X - 60 + (sc.x - 98) * s * 1.1)} ${f(Y - 112 * s + 56 * s)}H${f(X - 60 + (sc.x - 6) * s * 1.1)}`;
    for (const [w, o] of [[22, .1], [13, .18]]) b += K(car + e, c12.a, w, round + ` opacity="${o}"`) + K(bar, c12.amber, w, round + ` opacity="${o}"`);
    b += K(car + e, '#B9FBE0', 5.5, round) + K(bar, c12.amber, 5.5, round) + C(1474, Y, 8, '#fff');
    return b + T(30, 46, 21, 'CH1  50 mV', 'Telemetry-Regular', c12.a) + T(190, 46, 21, 'TIME  1 evening', 'Telemetry-Regular', c12.a) + T(1470, 46, 21, 'TRIG  auto', 'Telemetry-Regular', c12.amber, 'text-anchor="end"') + T(30, 476, 21, 'One line, no lifting.', 'Telemetry-Regular', c12.text) + T(1470, 476, 21, 'games and instruments', 'Telemetry-Regular', c12.text, 'text-anchor="end"');
  },
};
