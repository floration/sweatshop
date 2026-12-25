// Round 3, concepts 9 to 16
import { f, R, C, P, K, T, at, box, ringD, clip, range } from '../lib.mjs';
import { rail, lay, path, draw, solid, offs, railed, strip, first2, rest, area, ink, iso } from './core.mjs';

// ================= 9 HOME RUN =================
const c9 = { bg: '#C3D8E6', text: '#14284A', a: '#14284A', main: '#14284A', x: '#14284A', y: '#3A6CA8', z: '#F7F5EC', cream: '#F7F5EC', red: '#C23B4A' };
const W9 = word => lay(word, { h: 96, s: 24, gap: 9, w: { G: 116, S: 108, O: 114, F: 98, T: 112 } });
const run = p => { const W = W9('GGSOF'), s = 26, X = W.w + 9 + 56, y = 96 + 20 + s / 2; return { w: X + 56, h: y + s / 2, b: solid(W, p.a) + R(X - 56, 0, 112, 24, p.a) + R(X - s / 2, 24, s, 72, p.a) + strip([[X, 95.5], [X, y], [0, y]], 3, s, 6.6, [p.x, p.y, p.z], 32) }; };
export const nine = {
  n: 9, from: 'from 11, pushed', name: 'Home Run', idea: 'The T does not end at the baseline. Its foot turns left and runs back under the word as the stripe. From skiibal, DIALBALL and awalk.',
  H: 'StationClock-Bold', T: 'StationClock-Regular', C: c9, light: '#F7F5EC', inkOn: '#14284A', dark: '#14284A', paperOn: '#F7F5EC',
  pal: [['sky', '#C3D8E6', 'background'], ['navy', '#14284A', 'text, main'], ['blue', '#3A6CA8', 'support'], ['chalk', '#F7F5EC', 'support'], ['stitch', '#C23B4A', 'accent']],
  say: 'It went over the fence and through a window.', tool: 'dice', game: 'Skiibal', toolSize: 70, gameSize: 62,
  logo: run, gg: p => { const W = W9('GG'); return { w: W.w, h: 96, b: solid(W, p.a) }; }, panel: { bg: '#F7F5EC', text: '#14284A', C: c9 },
  icon: s => R(0, 0, 160, 160, c9.bg) + at(24, 12, 1, solid(lay('G', { h: 92, w: 116, s: 26 }), c9.a)) + (s > 40 ? strip([[127, 103.5], [127, 133], [-10, 133]], 3, 26, 6.8, [c9.x, c9.y, c9.z], 28) : K(rail([[127, 103], [127, 134], [-10, 134]], 0, false, 24), c9.y, 22)),
  banner: () => {
    let b = R(0, 0, 1500, 500, c9.bg) + R(1010, 52, 440, 92, c9.a) + R(1178, 143, 104, 90, c9.a) + strip([[1230, 232], [1230, 398], [-20, 398]], 3, 104, 26, [c9.x, c9.y, c9.z], 130);
    b += C(900, 178, 62, c9.cream) + clip(ringD(900, 178, 62), [-1, 1].map(s => C(900 + s * 92, 178, 62, 'none', `stroke="${c9.red}" stroke-width="5" stroke-dasharray="9 6"`)).join('')) + range(3, i => R(690 + i * 26, 268 - i * 22, 74 - i * 8, 7, c9.cream).replace('<rect', '<rect transform="rotate(-28 780 240)"')).join('');
    return b + at(70, 96, .92, solid(W9('GGSOF'), c9.a) + R(W9('GGSOF').w + 9, 0, 112, 24, c9.a) + R(W9('GGSOF').w + 53, 24, 24, 72, c9.a)) + T(72, 240, 29, 'Still rising', nine.H, c9.text) + T(72, 276, 22, 'Nobody has found the ball.', nine.T, c9.text);
  },
};

// ================= 10 HOUSE LINE =================
const c10 = { bg: '#1D4A3A', text: '#F4ECD6', a: '#F4ECD6', gg: '#E6C27C', main: '#E6C27C', deep: '#11302A', leaf: '#3C7A5E' };
// The first G is whole, the bottom arm of the second runs on under SOFT and turns up at the end.
const house = (p, end = 0) => { const h = 142, s = 30, t = 7.6, w = 118, g = 10, S = q => strip(q, 3, s, t, p.gg), W = lay('SOFT', { h: 100, s: 25, gap: 9, w: { S: 100, O: 104, F: 92, T: 100 } }), x0 = w + g, xs = x0 + w + g, X = xs + W.w + 12 + s / 2, m = s + (h - 3 * s) * .55 + s / 2;
  return { w: X + s / 2, h, xs, X, y: h - s / 2, b: railed(lay('G', { h, s, w }), 3, t, p.gg) + S([[x0 + w, s / 2], [x0 + s / 2, s / 2], [x0 + s / 2, h - s / 2], ...(end ? [[end, h - s / 2]] : [[X, h - s / 2, 26], [X, 0]])]) + S([[x0 + w - s / 2, h - s], [x0 + w - s / 2, m], [x0 + w * .47, m]]) + at(xs, 0, 1, solid(W, p.a)) }; };
export const ten = {
  n: 10, from: '2 x 11', name: 'House Line', idea: 'The rails of GG (2) and the stripe under the word (11) are the same line: it leaves the second G, runs under SOFT and turns up. From HEARTWOOD and ggscapes.',
  H: 'Touchline-Bold', T: 'Cityplanner-Regular', C: c10, light: '#F4ECD6', inkOn: '#1D4A3A', dark: '#11302A', paperOn: '#E6C27C',
  pal: [['bottle', '#1D4A3A', 'background'], ['cream', '#F4ECD6', 'text'], ['brass', '#E6C27C', 'main'], ['night', '#11302A', 'support'], ['leaf', '#3C7A5E', 'support']],
  say: 'Follow the line home. Mind the step at the end.', tool: 'scapes', game: 'Heartwood', toolSize: 76, gameSize: 66, ggScale: 1.1,
  logo: p => house(p), gg: p => { const W = lay('GG', { h: 120, s: 30, gap: 10, w: 118 }); return { w: W.w, h: 120, b: railed(W, 3, 7.6, p.gg) }; }, panel: { bg: '#11302A', text: '#F4ECD6', C: c10 }, gamePanel: { bg: '#E6C27C', text: '#11302A' },
  icon: s => { const n = s > 40 ? 3 : s > 20 ? 2 : 1, t = [30, 11, 7.8][n - 1], S = q => n > 1 ? strip(q, n, 30, t, c10.gg) : K(rail(q), c10.gg, 28); return R(0, 0, 160, 160, c10.bg) + S([[132, 35], [35, 35], [35, 125], [170, 125]]) + S([[117, 110], [117, 78], [78, 78]]); },
  banner: () => {
    const s = .86, y0 = 214, h = house(c10, 1700), y = h.y * s + y0; let b = R(0, 0, 1500, 500, c10.bg) + R(0, y + 13, 1500, 500 - y - 13, c10.deep);
    const S = (q, c = c10.gg) => strip(q, 3, 26, 6.5, c), hs = (x, w, hh, r) => S([[x, y], [x, y - hh], [x + w / 2, y - hh - r], [x + w, y - hh], [x + w, y]]);
    b += [800, 1108, 1460].map((x, i) => P(`M${x - 46} ${y - 40}L${x} ${y - 190 - i * 14}L${x + 46} ${y - 40}Z`, c10.leaf) + R(x - 7, y - 40, 14, 40, c10.leaf)).join('');
    b += hs(880, 160, 110, 80) + hs(1180, 210, 150, 104) + R(928, y - 74, 40, 40, c10.a) + R(1230, y - 130, 38, 38, c10.a) + R(1302, y - 130, 38, 38, c10.a) + R(1262, y - 70, 46, 57, c10.a) + C(1100, 84, 34, c10.a);
    return b + at(62, y0, s, h.b) + T(64, 420, 30, 'All on one line', ten.H, c10.a) + T(64, 456, 23, 'Two people, one street, a lot of trees', ten.T, c10.a);
  },
};

// ================= 11 LONG TAIL =================
const c11 = { bg: '#F0B9B4', text: '#3A1838', a: '#3A1838', main: '#3A1838', t: '#B02A58', cream: '#FCEFE6', deep: '#2A0F2A' };
// Lowercase, x-height 100, stroke 25.
const low = (word, p, n = 3, t = 6.6) => { const s = 25, sol = (q, c) => K(rail(q, 0, !!c), p.a, s, 'stroke-miterlimit="8"'); let x = 0, b = ''; const wd = { g: 100, s: 92, o: 98, f: 70, t: 70 };
  for (const l of word) { const w = wd[l]; b += at(x, 0, 1, l === 'g' ? sol([[s / 2, s / 2], [s / 2, 100 - s / 2], [w - s / 2, 100 - s / 2], [w - s / 2, s / 2]], 1) + strip([[w - s / 2, 100], [w - s / 2, 137.5], [2, 137.5]], n, s, t, p.t, 24) : l === 's' ? sol([[w, s / 2], [s / 2, s / 2], [s / 2, 50], [w - s / 2, 50], [w - s / 2, 100 - s / 2], [0, 100 - s / 2]]) : l === 'o' ? sol([[s / 2, s / 2], [s / 2, 100 - s / 2], [w - s / 2, 100 - s / 2], [w - s / 2, s / 2]], 1)
    : l === 'f' ? sol([[w, -25.5], [s / 2 + 8, -25.5], [s / 2 + 8, 100]]) + sol([[-2, s / 2], [w - 4, s / 2]]) : sol([[s / 2 + 8, -38], [s / 2 + 8, 100 - s / 2], [w, 100 - s / 2]]) + sol([[-2, s / 2], [w, s / 2]])); x += w + 10; }
  return { w: x - 10, h: 188, b: at(0, 38, 1, b) }; };
export const eleven = {
  n: 11, from: '2 x 11', name: 'Long Tail', idea: 'All lowercase. The tails of the gs are the rails from 2 with the round turn from 11. From moles and crabfox.',
  H: 'LifeSim-Bold', T: 'LifeSim-Regular', C: c11, light: '#FCEFE6', inkOn: '#3A1838', dark: '#3A1838', paperOn: '#FCEFE6',
  pal: [['pink', '#F0B9B4', 'background'], ['aubergine', '#3A1838', 'text, main'], ['raspberry', '#B02A58', 'accent'], ['milk', '#FCEFE6', 'support'], ['night', '#2A0F2A', 'support']],
  say: 'It followed us home and now it has a name.', tool: 'desk', game: 'Moles', toolSize: 66, gameSize: 62, ggScale: 1.38, ggDrop: -22,
  logo: p => low('ggsoft', p), gg: p => { const l = low('gg', p); return { w: l.w, h: 152, b: at(0, -38, 1, l.b) }; }, panel: { bg: '#FCEFE6', text: '#3A1838', C: c11 }, gamePanel: { bg: '#B02A58', text: '#FCEFE6' },
  icon: s => R(0, 0, 160, 160, c11.bg) + at(34, 12, .92, K(rail([[13, 13], [13, 84], [87, 84], [87, 13]], 0, true), c11.a, 26, 'stroke-miterlimit="8"') + (s > 40 ? strip([[87, 97], [87, 135], [0, 135]], 3, 26, 6.8, c11.t, 24) : K(rail([[87, 97], [87, 135], [0, 135]], 0, false, 22), c11.t, 26))),
  banner: () => {
    let b = R(0, 0, 1500, 500, c11.bg); const tail = (x, y, r, c) => strip([[x, -10], [x, y], [-20, y]], 3, 74, 19, c, r);
    b += tail(1400, 440, 100, c11.t) + R(1363, 0, 74, 40, c11.a) + strip([[1230, -10], [1230, 316], [880, 316]], 3, 74, 19, c11.a, 100) + strip([[1060, -10], [1060, 192], [880, 192]], 3, 74, 19, c11.cream, 90);
    return b + at(70, 74, 1.24, low('ggsoft', c11).b) + T(76, 372, 28, 'Pull gently', eleven.H, c11.text);
  },
};

// ================= 12 SHARED WALL =================
const c12 = { bg: '#FBF0BF', text: '#2B2458', a: '#2B2458', m: '#EE5A92', b: '#4AA6E0', main: '#EE5A92' };
const wall = (word, p) => { const s = 27, W = lay(word, { h: 104, s, gap: 9, w: { G: 112, S: 98, O: 104, F: 90, T: 98 } }), sh = s, g = c => railed(lay('G', { h: 104, s, w: 112 }), 3, 7, c), soft = word.length > 2 ? lay('SOFT', { h: 104, s, gap: 9, w: { S: 98, O: 104, F: 90, T: 98 } }) : null, d = p.mono ? 118 : 112 - sh / 2 - 3, x = d + 112 + 9;
  return { w: soft ? x + soft.w : x - 9, h: 104, b: iso(ink(g(p.m)) + ink(at(d, 0, 1, g(p.b)))) + (soft ? at(x, 0, 1, solid(soft, p.a)) : '') }; };
export const twelve = {
  n: 12, from: '2 x 8', name: 'Shared Wall', idea: 'The two railed Gs from 2 in the see-through inks from 8. They share one wall, and both inks mix there. From ggtexture and duel.',
  H: 'Ionframe-Bold', T: 'CornerOffice-Regular', caps: true, C: c12, light: '#FBF0BF', inkOn: '#2B2458', dark: '#2B2458', paperOn: '#FBF0BF',
  pal: [['butter', '#FBF0BF', 'background'], ['indigo', '#2B2458', 'text'], ['rose ink', '#EE5A92', 'main'], ['blue ink', '#4AA6E0', 'accent'], ['white', '#FFFFFF', 'support']],
  say: 'We can hear you through it. Nice song.', tool: 'texture', game: 'DUEL', toolSize: 48, gameSize: 62, ggScale: 1.15,
  logo: p => wall('GGSOFT', p), gg: p => wall('GG', p), panel: { bg: '#FFFFFF', text: '#2B2458', C: c12 }, gamePanel: { bg: '#2B2458', text: '#FBF0BF' },
  icon: s => { const n = s > 40 ? 3 : s > 20 ? 2 : 1, g = (c) => { const W = lay('G', { h: 100, w: 88, s: 25 }); return n > 1 ? railed(W, n, n > 2 ? 6.5 : 10, c) : solid(W, c); }; return R(0, 0, 160, 160, c12.bg) + (s > 20 ? iso(ink(at(10, 14, 1, g(c12.m))) + ink(at(62, 46, 1, g(c12.b)))) : at(18, 16, 1.28, solid(lay('G', { s: 26 }), c12.m))); },
  banner: () => {
    let b = R(0, 0, 1500, 500, c12.bg); const H = (y, c, x0 = 840, s = 70) => ink(offs(3, s, 17).map(o => R(x0, y + o - 8.5, 1520 - x0, 17, c)).join('')), V = (x, c, s = 70) => ink(offs(3, s, 17).map(o => R(x + o - 8.5, -10, 17, 520, c)).join(''));
    b += H(80, c12.m) + H(250, c12.m) + H(420, c12.m) + V(900, c12.b) + V(1070, c12.b) + V(1240, c12.b) + V(1410, c12.b) + [[985, 165], [1325, 165], [1155, 335]].map(([x, y]) => ink(R(x - 50, y - 50, 100, 100, c12.m)) + ink(R(x - 26, y - 26, 100, 100, c12.b))).join('');
    return iso(b + at(70, 126, 1.14, wall('GGSOFT', c12).b)) + T(74, 300, 28, 'THIN WALLS, GOOD COMPANY', twelve.H, c12.text);
  },
};

// ================= 13 PARTY WALL =================
const c13 = { bg: '#35193F', text: '#F6D3CF', a: '#F6D3CF', main: '#F6D3CF', deep: '#220D2B', mid: '#6A3B73', lemon: '#E9E08A' };
// Solid letters that overlap. Whatever two letters share is cut into rails.
const party = (word, p) => { const W = lay(word, { h: 112, s: 28, gap: -19, w: { G: 126, S: 120, O: 124, F: 110, T: 118 } }); let cut = '';
  for (let i = 0; i < W.L.length - 1; i++) { const x = W.L[i + 1].x, w = 19, t = 3.2; cut += clip(area(W, j => j === i), clip(area(W, j => j === i + 1), [0, 1, 2].map(k => R(x + k * (w - t) / 2, 0, t, 112, p.bg)).join(''), 'nonzero'), 'nonzero'); }
  return { w: W.w, h: 112, b: solid(W, p.a) + cut }; };
export const thirteen = {
  n: 13, from: '2 x 8', name: 'Party Wall', idea: 'The letters overlap like in 8, in one color. What two letters share is cut into the rails from 2. From ggdice and BREAK IT.',
  H: 'Grandstand-Bold', T: 'OpenWindow-Regular', numFont: 'OpenWindow-Regular', caps: true, C: c13, light: '#F6D3CF', inkOn: '#35193F', dark: '#220D2B', paperOn: '#F6D3CF',
  pal: [['plum', '#35193F', 'background'], ['blush', '#F6D3CF', 'text, main'], ['night', '#220D2B', 'support'], ['mauve', '#6A3B73', 'support'], ['lemon', '#E9E08A', 'accent']],
  say: 'What is yours is ours, and it has stripes.', tool: 'dice', game: 'BREAK IT', toolSize: 60, gameSize: 50,
  logo: p => party('GGSOFT', p), gg: p => party('GG', p), panel: { bg: '#220D2B', text: '#F6D3CF', C: { ...c13, bg: '#220D2B', a: '#E9E08A' } }, gamePanel: { bg: '#E9E08A', text: '#35193F' },
  icon: s => { const n = s > 40 ? 3 : 1, t = s > 40 ? 5 : 11; return s > 20 ? R(0, 0, 160, 160, c13.bg) + at(20, 20, 1, solid(lay('G', { h: 120, w: 120, s: 33 }), c13.a)) + [[20, 20], [20, 107], [107, 107]].map(([x, y]) => range(n, i => R(x + (n > 1 ? 5 + i * 9 : 11), y, t, 33, c13.bg)).join('')).join('') : R(0, 0, 160, 160, c13.bg) + at(18, 16, 1.24, solid(lay('G', { s: 27 }), c13.a)); },
  banner: () => {
    let b = R(0, 0, 1500, 500, c13.bg); const both = (d1, c1, d2, c2, x, w, n) => P(d1, c1) + P(d2, c2) + clip(d1, clip(d2, R(0, 0, 1500, 500, c13.bg) + range(n, i => R(x + i * w / n, 0, w / n * .56, 500, c1)).join('')));
    b += both(ringD(1000, 190, 150), c13.a, 'M1060 60H1290V330H1060Z', c13.a, 1060, 90, 4) + both(ringD(1335, 330, 140), c13.lemon, 'M1130 370H1330V520H1130Z', c13.lemon, 1230, 100, 4) + both('M820 520L940 380L1060 520Z', c13.mid, 'M960 440H1100V520H960Z', c13.mid, 960, 90, 4);
    return b + at(68, 130, 1.1, party('GGSOFT', c13).b) + T(72, 312, 28, 'WE SHARE EVERYTHING', thirteen.H, c13.text);
  },
};

// ================= 14 HIGH WATER =================
const c14 = { bg: '#E7F1F2', text: '#123A78', a: '#2C62C9', main: '#2C62C9', p: '#FF9DBE', m: '#8FE0C2', white: '#FFFFFF' };
const W14 = word => lay(word, { h: 100, s: 25, gap: 9, w: { G: 122, S: 114, O: 120, F: 104, T: 114 } });
const water = p => { const W = W14('GGSOFT'), X = W.w + 54, y = 74, L = [[p.m, 11], [p.p, -11]], ln = (c, d) => K(rail([[X, -10], [X, y], [-20, y]], d, false, 36), c, 15), o = { w: X + 20 + 20, h: 112 }; const all = L.map(([c, d]) => ln(c, d)).join('');
  o.b = at(20, 10, 1, p.mono ? all + K(path(W), p.bg, W.s + 6, 'stroke-miterlimit="8" stroke-linecap="square"') + solid(W, p.a) : iso(solid(W, p.a) + L.map(([c, d]) => ink(ln(c, d))).join(''))); return o; };
export const fourteen = {
  n: 14, from: '8 x 11', name: 'High Water', idea: 'The stripes from 11 have risen. They run straight across the feet of the letters in the see-through inks from 8. From AREA 69, divers and LIQUIDUS.',
  H: 'ExoPanel-Bold', T: 'Plainspoken-Regular', caps: true, C: c14, light: '#FFFFFF', inkOn: '#123A78', dark: '#123A78', paperOn: '#E7F1F2',
  pal: [['ice', '#E7F1F2', 'background'], ['deep', '#123A78', 'text'], ['blue', '#2C62C9', 'main'], ['pink ink', '#FF9DBE', 'accent'], ['mint ink', '#8FE0C2', 'support']],
  say: 'It is only up to our knees. Keep working.', tool: 'canvas', game: 'DIVERS', toolSize: 54, gameSize: 60,
  logo: water, gg: p => { const W = W14('GG'); return { w: W.w, h: 100, b: solid(W, p.a) + (p.mono ? '' : iso('')) }; }, panel: { bg: '#8FE0C2', text: '#123A78', C: { ...c14, a: '#123A78' } }, gamePanel: { bg: '#123A78', text: '#FF9DBE' },
  icon: s => { const W = lay('G', { h: 116, w: 116, s: 30 }); return iso(R(0, 0, 160, 160, c14.bg) + at(22, 16, 1, solid(W, c14.a)) + (s > 20 ? ink(R(0, 84, 160, 20, c14.p)) + ink(R(0, 112, 160, 20, c14.m)) : '')); },
  banner: () => {
    let b = R(0, 0, 1500, 500, c14.bg) + C(1330, 110, 58, c14.p); const B = [[850, 90, 210], [950, 70, 300], [1030, 120, 170], [1160, 80, 360], [1250, 130, 240], [1390, 80, 190]];
    b += B.map(([x, w, h], i) => R(x, 470 - h, w, h + 40, c14.a) + range(Math.floor(h / 40), j => range(Math.floor(w / 26), k => (i + j * 2 + k) % 3 ? '' : R(x + 9 + k * 26, 484 - h + j * 36, 11, 16, c14.bg)).join('')).join('')).join('');
    [[c14.p, 350], [c14.m, 390], [c14.p, 430], [c14.m, 470]].forEach(([c, y], i) => { b += ink(K(rail([[-20, y], [1520, y]]), c, 26)); });
    return iso(b + at(50, 96, 1.0, water(c14).b)) + T(72, 270, 28, 'UP TO THE KNEES', fourteen.H, c14.text);
  },
};

// ================= 15 RUNOFF =================
const c15 = { bg: '#C43B25', text: '#FFF4DF', x: '#FBE7C4', y: '#F4AE8C', d: '#4A0F1C', a: '#FBE7C4', main: '#4A0F1C' };
const off = (word, p, lines = true, tail = 34) => { const s = 25, v = 14, W = lay(word, { h: 104, s, gap: p.mono ? -v : -v, w: { G: 116, S: 110, O: 114, F: 100, T: 110 } }), n = word.length - 1; let b = '';
  W.L.forEach((q, i) => { b += solid(W, i % 2 ? p.y : p.x, j => j === i); });
  for (let i = 0; i < n; i++) { const x = W.L[i + 1].x, A = area(W, j => j === i), B = area(W, j => j === i + 1); b += clip(A, clip(B, p.mono ? R(x, 0, v, 104, p.bg) + R(x + v / 2 - 2, 0, 4, 104, p.a) : R(x, 0, v, 104, p.d), 'nonzero'), 'nonzero'); }
  const st = 17; if (lines) b += range(n, i => { const x = W.L[i + 1].x + v / 2, y = 104 + 13 + (n - 1 - i) * st; return K(rail([[x, i === n - 1 ? s : 104], [x, y], [W.w + tail, y]], 0, false, 11), p.d, p.mono ? 7 : 9); }).join('');
  return { w: W.w + (lines ? tail : 0), h: lines ? 104 + 13 + (n - 1) * st + 5 : 104, b, W, st }; };
export const fifteen = {
  n: 15, from: '8 x 11', name: 'Runoff', idea: 'Wherever two letters overlap (8), the extra ink runs down and turns into a stripe under the word (11). Five overlaps, five lines. From ggpaint, BIGBOX and GRIM TROOP.',
  H: 'Skyscraper-Bold', T: 'Touchline-Regular', caps: true, C: c15, light: '#FBE7C4', inkOn: '#4A0F1C', dark: '#4A0F1C', paperOn: '#FBE7C4',
  pal: [['vermilion', '#C43B25', 'background'], ['light', '#FFF4DF', 'text'], ['cream', '#FBE7C4', 'support'], ['peach', '#F4AE8C', 'support'], ['wine', '#4A0F1C', 'main']],
  say: 'Do not tilt the can. Too late, we have a logo.', tool: 'paint', game: 'GRIM TROOP', toolSize: 78, gameSize: 62, ggScale: 1.1,
  logo: p => off('GGSOFT', p), gg: p => off('GG', p, false), panel: { bg: '#4A0F1C', text: '#FBE7C4', C: { ...c15, d: '#C43B25' } }, gamePanel: { bg: '#4A0F1C', text: '#F4AE8C' },
  icon: s => { const W = lay('G', { h: 96, w: 112, s: 25 }); return R(0, 0, 160, 160, c15.bg) + at(16, 14, 1, solid(W, c15.x)) + (s > 40 ? range(3, i => K(rail([[45 + i * 33 - 12, 110], [45 + i * 33 - 12, 147 - i * 14], [170, 147 - i * 14]], 0, false, 9), c15.d, 8)).join('') : range(s > 20 ? 2 : 1, i => K(rail([[34 + i * 44, 110], [34 + i * 44, 145 - i * 20], [170, 145 - i * 20]], 0, false, 6), c15.d, s > 20 ? 12 : 18)).join('')); },
  banner: () => {
    const s = 1.12, L = off('GGSOFT', c15, true, 0), W = L.W; let b = R(0, 0, 1500, 500, c15.bg) + at(70, 74, s, off('GGSOFT', c15, true, 60).b); const x0 = 70 + (W.w + 59) * s;
    // the five lines spread out, get thick, and drip off the edge
    range(5, i => { const y = 74 + (117 + (4 - i) * 17) * s, ex = 958 + i * 118, pts = [[x0 - 4, y], [ex, y], [ex, 520]]; b += K(rail(pts, 0, false, 40), c15.d, 9 * s); });
    range(5, i => { const ex = 958 + i * 118, h = [70, 150, 105, 175, 120][i]; b += R(ex - 41, 500 - h, 82, h + 90, c15.d, 41); });
    return b + T(72, 372, 40, 'IT WAS LIKE THIS WHEN WE GOT HERE', fifteen.H, c15.text) + T(72, 408, 25, 'Tools and games, still wet', fifteen.T, c15.text) + C(1180, 110, 62, c15.x) + clip(ringD(1180, 110, 62), C(1262, 110, 62, c15.d)) + C(1262, 110, 62, 'none') + clip(`M1100 0H1500V300H1100Z${ringD(1180, 110, 62)}`, C(1262, 110, 62, c15.y));
  },
};

// ================= 16 FULL HOUSE =================
const c16 = { bg: '#D9DCD4', text: '#152238', a: '#152238', gg: '#152238', main: '#152238', u: '#3F7FD0', v: '#7FC0E6', d: '#152F6B', white: '#F6F6EF' };
const full = (p, tail = 1) => { const s = 25, v = 14, G = lay('GG', { s, gap: 8, w: 104 }), W = lay('SOFT', { s, gap: -v, w: { S: 108, O: 110, F: 98, T: 108 } }), x = G.w + 8, X = x + W.w + 30, st = 26, y = 100 + 13 + st / 2; let b = '';
  if (p.mono) { const M = lay('SOFT', { s, gap: 6, w: { S: 94, O: 94, F: 82, T: 94 } }); b = solid(M, p.a); } else { W.L.forEach((q, i) => { b += solid(W, i % 2 ? p.v : p.u, j => j === i); }); for (let i = 0; i < 3; i++) b += clip(area(W, j => j === i), clip(area(W, j => j === i + 1), R(W.L[i + 1].x, 0, v, 100, p.d), 'nonzero'), 'nonzero'); }
  return { w: X + st / 2, h: y + st / 2 + 12, b: at(0, 12, 1, railed(G, 3, 6.5, p.gg) + at(x, 0, 1, b) + (tail ? strip([[X, -12], [X, y], [0, y]], 3, st, 6.6, [p.d, p.u, p.v], 32) : '')) }; };
export const sixteen = {
  n: 16, from: '2 x 8 x 11', name: 'Full House', idea: 'All three at once: the railed GG from 2, the overlapping letters from 8, the turning stripe from 11. Held together by one family of blues. From all the tools.',
  H: 'Telemetry-Bold', T: 'Telemetry-Regular', C: c16, light: '#F6F6EF', inkOn: '#152238', dark: '#152238', paperOn: '#D9DCD4',
  pal: [['stone', '#D9DCD4', 'background'], ['ink', '#152238', 'text, main'], ['navy', '#152F6B', 'support'], ['blue', '#3F7FD0', 'accent'], ['sky', '#7FC0E6', 'support'], ['chalk', '#F6F6EF', 'support']],
  say: 'We could not agree, so we built all of them.', tool: 'instruments', game: 'Curio', toolSize: 48, gameSize: 62, ggScale: 1.1,
  logo: p => full(p), gg: p => { const G = lay('GG', { s: 25, gap: 8, w: 104 }); return { w: G.w, h: 100, b: railed(G, 3, 6.5, p.gg) }; }, panel: { bg: '#7FC0E6', text: '#152238', C: c16 },
  icon: s => { const W = lay('G', { h: 98, w: 116, s: 26 }); return R(0, 0, 160, 160, c16.bg) + at(22, 14, 1, s > 40 ? railed(W, 3, 6.8, c16.gg) : solid(W, c16.gg)) + (s > 40 ? ['d', 'u', 'v'].map((k, i) => R(0, 122 + i * 11, 160, 7.4, c16[k])).join('') : R(0, 124, 160, 24, c16.u)); },
  banner: () => {
    let b = R(0, 0, 1500, 500, c16.bg); const S = (q, r, c = [c16.d, c16.u, c16.v]) => strip(q, 3, 70, 18, c, r);
    b += S([[1500, 60], [1500, 60.1]].length ? [[1390, -20], [1390, 420], [-20, 420]] : [], 110);
    const A = 'M850 90H1050V290H850Z', B = ringD(1060, 240, 110); b += P(A, c16.u) + P(B, c16.v) + clip(A, P(B, c16.d));
    b += strip([[1215, 80], [1215, 170], [1305, 170], [1305, 80]].map(([x, y]) => [x - 0, y - 0]), 3, 40, 10, c16.a, 0, true);
    return b + at(70, 98, 1.0, full(c16, 0).b) + T(72, 274, 29, 'Everyone gets a corner', sixteen.H, c16.text) + T(72, 310, 22, 'Tools, games, and a stripe to tie it up', sixteen.T, c16.text);
  },
};
