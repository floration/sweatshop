// Round 3, concepts 1 to 8
import { f, R, C, P, K, T, at, box, ringD, clip, range } from '../lib.mjs';
import { rail, lay, path, draw, solid, offs, railed, strip, first2, rest, area, ink, lamp, iso } from './core.mjs';

// ================= 1 THREE RAILS =================
const c1 = { bg: '#E8E3D3', text: '#1D1C1A', main: '#B3321F', a: '#1D1C1A', gg: '#B3321F', stone: '#CFC7B0', blue: '#1E4A78', green: '#1F5A4C' };
const W1 = word => lay(word, { s: 25, gap: 8, w: { G: 100, S: 94, O: 98, F: 86, T: 92 } });
const rails1 = (word, p) => { const w = W1(word); return { w: w.w, h: 100, b: railed(w, 3, 6.5, p.gg, first2) + solid(w, p.a, rest) }; };
export const one = {
  n: 1, from: 'from 2, refined', name: 'Three Rails', idea: 'The same catalog logo with a cleaner G: the arm ends in one flat cut and the opening is wider. From ggtracker and flie.',
  H: 'CornerOffice-Bold', T: 'CornerOffice-Regular', C: c1, light: '#E8E3D3', inkOn: '#1D1C1A', dark: '#1D1C1A', paperOn: '#E8E3D3',
  pal: [['paper', '#E8E3D3', 'background'], ['ink', '#1D1C1A', 'text'], ['red', '#B3321F', 'main'], ['stone', '#CFC7B0', 'support'], ['blue', '#1E4A78', 'support'], ['green', '#1F5A4C', 'accent']],
  say: 'Page four: things that make noise.', tool: 'tracker', game: 'Flie', toolSize: 60, gameSize: 62,
  logo: p => rails1('GGSOFT', p), gg: p => rails1('GG', p), panel: { bg: '#CFC7B0', text: '#1D1C1A', C: c1 },
  icon: s => { const w = W1('G'); return R(0, 0, 160, 160, c1.main) + (s > 40 ? at(22, 22, 1.16, railed(w, 3, 6.7, c1.bg)) : s > 20 ? at(16, 16, 1.28, railed(w, 2, 9.4, c1.bg)) : at(20, 20, 1.2, solid(w, c1.bg))); },
  banner: () => {
    const W = lay('G', { h: 640, w: 700, s: 165 });
    return R(0, 0, 1500, 500, c1.bg) + clip('M790 0H1500V500H790Z', R(790, 0, 710, 500, c1.main) + at(850, 56, 1, railed(W, 3, 42, c1.bg))) + at(70, 152, 636 / W1('GGSOFT').w, rails1('GGSOFT', c1).b) +
      R(70, 70, 636, 5, c1.a) + T(70, 116, 27, 'Catalog No. 3', one.H, c1.a) + T(706, 116, 27, '2026', one.H, c1.a, 'text-anchor="end"') + R(70, 304, 636, 5, c1.a) + T(70, 352, 25, 'Tools for drawing, carving and noise', one.H, c1.a) + T(70, 388, 22, 'Games for the rest of the evening', one.T, c1.a);
  },
};

// ================= 2 OVERPRINT =================
const c2 = { bg: '#FCFBF7', text: '#26305E', r: '#FF6A55', y: '#FFD640', b: '#62BDEB', p: '#F78FC0', g: '#57CDA4', main: '#FF6A55' };
const k2 = ['r', 'y', 'b', 'p', 'y', 'g'];
const W2 = (word, gap) => lay(word, { s: 25, gap, w: { G: 110, S: 104, O: 108, F: 94, T: 104 } });
const inks = (word, p) => { const W = W2(word, p.mono ? 6 : -14); return { w: W.w, h: 100, b: iso(W.L.map((q, i) => ink(solid(W, p[k2[i]], j => j === i))).join('')) }; };
export const two = {
  n: 2, from: 'from 8, refined', name: 'Overprint', idea: 'Lighter see-through inks in a new order. Every overlap now makes a clear color, none of them turns to mud. From ggpaint, ggcanvas and zeggle.',
  H: 'CommonGround-Bold', T: 'OpenWindow-Regular', C: c2, light: '#FCFBF7', inkOn: '#26305E', dark: '#26305E', paperOn: '#FCFBF7',
  pal: [['paper', '#FCFBF7', 'background'], ['navy', '#26305E', 'text'], ['coral ink', '#FF6A55', 'main'], ['yellow ink', '#FFD640', 'accent'], ['sky ink', '#62BDEB', 'support'], ['pink ink', '#F78FC0', 'support']],
  say: 'Let it dry before you decide it was a mistake.', tool: 'paint', game: 'Zeggle', toolSize: 66, gameSize: 62,
  logo: p => inks('GGSOFT', p), gg: p => inks('GG', p), panel: { bg: '#FFFFFF', text: '#26305E', C: c2 }, gamePanel: { bg: '#26305E', text: '#FFD640' },
  icon: s => { const W = lay('G', { w: 104, s: 25 }); return R(0, 0, 160, 160, c2.bg) + (s > 20 ? iso(ink(at(12, 12, 1.12, solid(W, c2.p))) + ink(at(32, 36, 1.12, solid(W, s > 40 ? c2.b : '#A9DCF5')))) : at(16, 18, 1.24, solid(W, c2.p))); },
  banner: () => {
    let b = R(0, 0, 1500, 500, c2.bg);
    b += ink(C(1000, 150, 200, c2.y)) + ink(C(1240, 300, 220, c2.p)) + ink(R(1206, 230, 340, 110, c2.b)) + ink(P('M870 520L1070 250L1270 520Z', c2.r)) + ink(P('M1290 -10H1510V210Z', c2.g)) + ink(R(-10, 420, 640, 34, c2.y)) + ink(R(-10, 438, 480, 34, c2.b)) + ink(R(300, 400, 34, 110, c2.p));
    return iso(b + at(76, 130, 1.18, inks('GGSOFT', c2).b)) + T(80, 304, 30, 'Six inks, one pass', two.H, c2.text);
  },
};

// ================= 3 SIDE B =================
const c3 = { bg: '#D5E0D0', text: '#12332B', a: '#12332B', main: '#12332B', x: '#1F6B55', y: '#4FA083', z: '#93C6A8', cream: '#F6F3E4', plum: '#7A2F4A' };
const W3 = word => lay(word, { h: 92, s: 22.5, gap: 8, w: { G: 122, S: 114, O: 122, F: 104, T: 112 } });
const side = p => { const w = W3('GGSOFT'), s = 33, X = w.w + 34; return { w: X + s / 2, h: 154, b: at(0, 16, 1, solid(w, p.a)) + strip([[X, 0], [X, 154 - s / 2], [0, 154 - s / 2]], 3, s, 8.6, [p.x, p.y, p.z], 40) }; };
export const three = {
  n: 3, from: 'from 11, refined', name: 'Side B', idea: 'Same letters, same turn at the end, but the stripe is now three greens of one family. From ggmusic and ggtracker.',
  H: 'Northbound-Bold', T: 'Northbound-Regular', C: c3, light: '#F6F3E4', inkOn: '#12332B', dark: '#12332B', paperOn: '#D5E0D0',
  pal: [['celadon', '#D5E0D0', 'background'], ['bottle', '#12332B', 'text, main'], ['pine', '#1F6B55', 'support'], ['jade', '#4FA083', 'support'], ['mint', '#93C6A8', 'support'], ['plum', '#7A2F4A', 'accent']],
  say: 'Ninety minutes, both sides, no skipping.', tool: 'music', game: 'Hearsay', toolSize: 62, gameSize: 60,
  logo: side, gg: p => { const w = W3('GG'); return { w: w.w, h: 92, b: solid(w, p.a) }; }, panel: { bg: '#93C6A8', text: '#12332B', C: c3 }, gamePanel: { bg: '#7A2F4A', text: '#F6F3E4' },
  icon: s => { const W = lay('G', { h: 88, w: 116, s: 22 }); return R(0, 0, 160, 160, c3.bg) + at(22, 18, 1, solid(W, c3.a)) + ['x', 'y', 'z'].map((k, i) => s > 40 ? R(0, 120 + i * 13, 160, 9, c3[k]) : i < 2 ? R(0, 122 + i * 20, 160, 20, c3[k]) : '').join(''); },
  banner: () => {
    let b = R(0, 0, 1500, 500, c3.bg); const S = (q, r) => strip(q, 3, 78, 20, [c3.x, c3.y, c3.z], r);
    b += S([[-40, 410], [820, 410], [820, 80], [1540, 80]], 90) + S([[1540, 440], [960, 440], [960, 520]], 60);
    const tape = (x, y, t, rot, l) => at(x, y, 1, R(-128, -80, 256, 160, c3.a, 12) + R(-112, -66, 224, 96, c3.cream, 6) + R(-112, -40, 224, 24, l) + T(-100, -45, 17, t, three.H, c3.a) + R(-62, -8, 124, 34, c3.a, 17) + [-40, 40].map(q => C(q, 9, 12, c3.cream) + range(6, i => R(-1.8, -12, 3.6, 6, c3.a).replace('<rect', `<rect transform="translate(${q} 9) rotate(${i * 60})"`)).join('') + C(q, 9, 6, c3.cream)).join('') + P('M-78 80L-66 44H66L78 80Z', '#2B5147') + [-42, 42].map(q => C(q, 64, 5, c3.bg)).join(''), rot);
    b += tape(1010, 232, 'ggtracker demo', -5, c3.y) + tape(1310, 262, 'for the car', 4, c3.plum);
    return b + at(70, 124, .88, solid(W3('GGSOFT'), c3.a)) + T(72, 264, 30, 'Turn it over', three.H, c3.a) + T(72, 300, 22, 'Side A was the serious one.', three.T, c3.a);
  },
};

// ================= 4 DOUBLE STACK =================
const c4 = { bg: '#113C48', text: '#F5EBD7', main: '#F0A48A', a: '#F5EBD7', gg: '#F0A48A', deep: '#0A2830', mid: '#2B6573' };
const stack = p => { const g = lay('GG', { h: 146, s: 39, gap: 14, w: 190 }), s = lay('SOFT', { h: 62, s: 17, gap: 10, w: 91 }); return { w: 394, h: 222, b: railed(g, 3, 10, p.gg) + at(0, 160, 1, solid(s, p.a)) }; };
export const four = {
  n: 4, from: 'from 2, pushed', name: 'Double Stack', idea: 'GG and SOFT stop sharing a line. The rails get huge and stand on a solid SOFT of exactly the same width: one block, one stamp. From SOKOBANBAN and HEARTWOOD.',
  H: 'TinRoof-Bold', T: 'Spreadsheet-Regular', C: c4, light: '#F5EBD7', inkOn: '#113C48', dark: '#0A2830', paperOn: '#F5EBD7',
  pal: [['petrol', '#113C48', 'background'], ['cream', '#F5EBD7', 'text'], ['salmon', '#F0A48A', 'main'], ['deep', '#0A2830', 'support'], ['slate', '#2B6573', 'support']],
  say: 'This side up. The other side is also up.', tool: 'sculpt', game: 'Sokobanban', toolSize: 66, gameSize: 56,
  logo: stack, gg: p => { const g = lay('GG', { h: 146, s: 39, gap: 14, w: 180 }); return { w: g.w, h: 146, b: railed(g, 3, 10, p.gg) }; }, panel: { bg: '#0A2830', text: '#F5EBD7', C: c4 }, gamePanel: { bg: '#F0A48A', text: '#0A2830' },
  icon: s => { const W = lay('G', { h: 96, w: 124, s: 26 }); return R(0, 0, 160, 160, c4.bg) + at(18, 14, 1, s > 40 ? railed(W, 3, 6.8, c4.gg) : solid(W, c4.gg)) + R(18, s > 40 ? 120 : 122, 124, 26, c4.a); },
  banner: () => {
    let b = R(0, 0, 1500, 500, c4.bg) + R(0, 440, 1500, 60, c4.deep); b += at(76, 58, 1.72, stack(c4).b);
    const rb = (x, y, w, h, c) => strip([[x + 20, y + 20], [x + 20, y + h - 20], [x + w - 20, y + h - 20], [x + w - 20, y + 20]], 3, 40, 9.6, c, 0, true), so = (x, y, w, h, c, t, tc) => R(x, y, w, h, c) + T(x + w / 2, y + h / 2 + 11, 30, t, four.H, tc, 'text-anchor="middle"');
    b += rb(840, 320, 200, 120, c4.gg) + so(1050, 320, 190, 120, c4.a, 'ggdice', c4.bg) + rb(1250, 320, 180, 120, c4.mid) + so(890, 220, 230, 90, c4.mid, 'ggsculpt', c4.a) + rb(1130, 190, 160, 120, c4.a) + so(1300, 250, 130, 60, c4.gg, 'murk', c4.deep) + so(840 + 90, 130, 190, 80, c4.gg, 'ggtext', c4.deep) + rb(1140, 70, 140, 110, c4.gg);
    return b;
  },
};

// ================= 5 COUNTDOWN =================
const c5 = { bg: '#D9A036', text: '#2A1A12', main: '#2A1A12', a: '#2A1A12', pale: '#F4DFAE', rust: '#8C3B1E' };
const RC = [[5, 3.5], [4, 4.6], [3, 6.9], [2, 11]];
const count = (word, p) => { const W = lay(word, { h: 104, s: 27, gap: 10, w: { G: 106, S: 98, O: 104, F: 88, T: 98 } }); return { w: W.w, h: 104, b: W.L.map((q, i) => RC[i] ? railed(W, RC[i][0], RC[i][1], p.a, j => j === i) : solid(W, p.a, j => j === i)).join('') }; };
export const five = {
  n: 5, from: 'from 2, pushed', name: 'Countdown', idea: 'Five rails, four, three, two, and then solid. The word builds itself up while you read it. One ink on one color. From DIALBALL, coastr and ggtext.',
  H: 'TightSqueeze-Bold', T: 'StationClock-Regular', caps: true, C: c5, light: '#F4DFAE', inkOn: '#2A1A12', dark: '#2A1A12', paperOn: '#D9A036',
  pal: [['ochre', '#D9A036', 'background'], ['umber', '#2A1A12', 'text, main'], ['straw', '#F4DFAE', 'support'], ['rust', '#8C3B1E', 'accent']],
  say: 'Five, four, three, two, oh, it already started.', tool: 'text', game: 'COASTR', toolSize: 78, gameSize: 66,
  logo: p => count('GGSOFT', p), gg: p => count('GG', p), panel: { bg: '#2A1A12', text: '#F4DFAE', C: { ...c5, a: '#D9A036' } }, gamePanel: { bg: '#8C3B1E', text: '#F4DFAE' },
  icon: s => { const W = lay('G', { s: 26 }); return R(0, 0, 160, 160, c5.bg) + at(20, 20, 1.2, s > 40 ? railed(W, 4, 4.4, c5.a) : s > 20 ? railed(W, 2, 9.6, c5.a) : solid(W, c5.a)); },
  banner: () => {
    let b = R(0, 0, 1500, 500, c5.bg) + at(72, 92, 1.12, count('GGSOFT', c5).b);
    const w = 300; [5, 4, 3, 2, 1].forEach((n, i) => { const cx = 150 + i * w; b += i ? R(i * w - 2, 270, 4, 230, c5.a) : ''; const r = 82; b += n === 1 ? C(cx, 385, r, c5.rust) : range(n, k => { const t = 41 / (2 * n - 1) * 1.15, z = (41 - t) / (n - 1); return `<circle cx="${cx}" cy="385" r="${f(r - t / 2 - k * z)}" fill="none" stroke="${c5.a}" stroke-width="${f(t)}"/>`; }).join(''); b += T(cx, n === 1 ? 406 : 401, n === 1 ? 58 : 46, n === 1 ? 'GO' : n, five.H, n === 1 ? c5.pale : c5.a, 'text-anchor="middle"'); });
    return b + R(0, 268, 1500, 4, c5.a) + T(1428, 140, 44, 'READY WHEN YOU ARE', five.H, c5.a, 'text-anchor="end"') + T(1428, 182, 26, 'No installer. It is one file.', five.T, c5.a, 'text-anchor="end"');
  },
};

// ================= 6 TWO PLATES =================
const c6 = { bg: '#F5F2EA', text: '#152B47', a: '#152B47', main: '#FF5F8F', p: '#FF6796', t: '#1FB3AA' };
const W6 = word => lay(word, { s: 26, gap: 20, w: { G: 102, S: 94, O: 100, F: 88, T: 94 } });
const plates = (word, p, d = 9) => { const W = W6(word); return { w: W.w + d, h: 100 + d, b: p.mono ? at(d, d, 1, solid(W, p.a)) + K(path(W), p.bg, W.s + 5, 'stroke-miterlimit="8" stroke-linecap="square"') + solid(W, p.a) : iso(ink(solid(W, p.p)) + ink(at(d, d, 1, solid(W, p.t)))) }; };
export const six = {
  n: 6, from: 'from 8, pushed', name: 'Two Plates', idea: 'The whole word printed twice, pink then teal, and the paper slipped. Where both plates agree it turns dark. From zeggle, ggcanvas and ggeocities.',
  H: 'Plainspoken-Bold', T: 'Plainspoken-Regular', C: c6, light: '#F5F2EA', inkOn: '#152B47', dark: '#152B47', paperOn: '#F5F2EA',
  pal: [['stock', '#F5F2EA', 'background'], ['both', '#152B47', 'text'], ['pink plate', '#FF6796', 'main'], ['teal plate', '#1FB3AA', 'accent'], ['gray', '#C9C5B9', 'support']],
  say: 'The printer calls it an error. We ordered two thousand.', tool: 'canvas', game: 'GGeocities', toolSize: 62, gameSize: 56, ggScale: 1.08,
  logo: p => plates('GGSOFT', p), gg: p => plates('GG', p), panel: { bg: '#FFFFFF', text: '#152B47', C: c6 }, gamePanel: { bg: '#152B47', text: '#FF9DBC' },
  icon: s => { const W = lay('G', { w: 104, h: 104, s: 28 }), d = s > 40 ? 12 : 14; return R(0, 0, 160, 160, c6.bg) + at(21, 21, s > 40 ? 1.02 : 1.02, iso(ink(solid(W, c6.p)) + ink(at(d, d, 1, solid(W, c6.t))))); },
  banner: () => {
    const W = lay('G', { h: 560, w: 600, s: 150 }), g = c => solid(W, c), reg = (x, y) => K(`M${x - 22} ${y}H${x + 22}M${x} ${y - 22}V${y + 22}`, c6.text, 2.4) + C(x, y, 12, 'none', `stroke="${c6.text}" stroke-width="2.4"`);
    let b = R(0, 0, 1500, 500, c6.bg) + ink(at(810, -40, 1, g(c6.p))) + ink(at(862, 12, 1, g(c6.t)));
    b += ink(range(10, i => range(4, j => C(90 + i * 34, 366 + j * 30, 3 + i * 1.15, c6.p)).join('')).join('')) + ink(range(10, i => range(4, j => C(101 + i * 34, 374 + j * 30, 14.4 - i * 1.15, c6.t)).join('')).join(''));
    return iso(b + at(74, 126, .94, plates('GGSOFT', c6).b)) + reg(44, 44) + reg(740, 44) + reg(740, 456) + T(78, 300, 29, 'Close enough', six.H, c6.text) + [c6.p, c6.t, c6.text].map((c, i) => R(560 + i * 40, 360, 40, 40, c)).join('');
  },
};

// ================= 7 SPOTLIGHTS =================
const c7 = { bg: '#0F0D16', text: '#F5F1E8', a: '#F5F1E8', main: '#F5F1E8', r: '#E93A52', g: '#1F9E62', b: '#3F5BEA', floor: '#1D1929' };
const W7 = (word, gap) => lay(word, { s: 27, h: 104, gap, w: { G: 114, S: 108, O: 112, F: 98, T: 108 } });
const gels = (word, p) => { const W = W7(word, p.mono ? 6 : -17); return { w: W.w, h: 104, b: iso(W.L.map((q, i) => lamp(solid(W, p['rgb'[i % 3]], j => j === i))).join('')) }; };
export const seven = {
  n: 7, from: 'from 8, pushed', name: 'Spotlights', idea: 'Overprint with the lights off. Ink gets darker where it meets, light gets brighter. Three stage lamps make every color here. From twilight, ggshaders and caustica.',
  H: 'NebulaSoft-Bold', T: 'Cityplanner-Regular', C: c7, light: '#F5F1E8', inkOn: '#0F0D16', dark: '#0F0D16', paperOn: '#F5F1E8',
  pal: [['house dark', '#0F0D16', 'background'], ['full light', '#F5F1E8', 'text'], ['red gel', '#E93A52', 'main'], ['green gel', '#1F9E62', 'support'], ['blue gel', '#3F5BEA', 'support'], ['floor', '#1D1929', 'support']],
  say: 'Please stand where all three of them meet.', tool: 'shaders', game: 'Twilight', toolSize: 54, gameSize: 60, ggScale: 1.1,
  logo: p => gels('GGSOFT', p), gg: p => gels('GG', p), panel: { bg: '#1D1929', text: '#F5F1E8', C: c7 }, gamePanel: { bg: '#F5F1E8', text: '#0F0D16' },
  icon: s => { const W = lay('G', { w: 100, h: 100, s: 27 }), d = s > 40 ? 11 : 9; return R(0, 0, 160, 160, c7.bg) + iso(R(0, 0, 160, 160, c7.bg) + [['r', 0], ['g', 1], ['b', 2]].map(([k, i]) => lamp(at(30 - d + i * d, 30 - d + i * d, 1, solid(W, c7[k])))).join('')); },
  banner: () => {
    let b = R(0, 0, 1500, 500, c7.bg) + R(0, 360, 1500, 140, c7.floor); const E = (x, y, w, h, c) => `<ellipse cx="${x}" cy="${y}" rx="${w}" ry="${h}" fill="${c}"/>`;
    const L = [[930, 1080, 'r'], [1180, 1180, 'g'], [1430, 1280, 'b']]; for (const [x, tx, k] of L) b += lamp(`<g opacity=".42">${P(`M${x - 14} 62L${tx - 170} 420H${tx + 170}L${x + 14} 62Z`, c7[k])}</g>`) + lamp(E(tx, 420, 170, 46, c7[k]));
    b = iso(b + at(74, 138, 1.1, gels('GGSOFT', c7).b));
    b += R(860, 22, 640, 8, '#3A3450') + L.map(([x, tx]) => at(x, 48, 1, R(-22, -26, 44, 52, '#3A3450', 5) + R(-28, 18, 56, 14, '#5B5378', 3), (x - tx) / 7)).join('');
    return b + T(78, 306, 29, 'Now with all the lights on', seven.H, c7.text);
  },
};

// ================= 8 DASHBOARD =================
const c8 = { bg: '#38231A', text: '#F3E3C6', a: '#F3E3C6', main: '#F3E3C6', x: '#7A5038', y: '#B5835A', z: '#E3BE8E', deep: '#24150F', teal: '#6FA8A0' };
const dash = (word, p, m = 62) => { const W = lay(word, { h: 84, s: 21, gap: 9, w: { G: 114, S: 106, O: 112, F: 96, T: 106 } }), w = W.w + 2 * m, h = 84 + 2 * m - 12; return { w, h, b: strip(box(16, 16, w - 32, h - 32).reverse(), 3, 32, 8, p.mono ? p.a : [p.x, p.y, p.z], 30, true) + at(m, m - 6, 1, solid(W, p.a)) }; };
export const eight = {
  n: 8, from: 'from 11, pushed', name: 'Dashboard', idea: 'The stripe goes all the way round and the word becomes a badge for a glove box. From CARLAND and ggmusic.',
  H: 'WarmMilk-Bold', T: 'LifeSim-Regular', C: c8, light: '#F3E3C6', inkOn: '#38231A', dark: '#24150F', paperOn: '#E3BE8E',
  pal: [['walnut', '#38231A', 'background'], ['ivory', '#F3E3C6', 'text, main'], ['leather', '#7A5038', 'support'], ['tan', '#B5835A', 'support'], ['sand', '#E3BE8E', 'support'], ['dial', '#6FA8A0', 'accent']],
  say: 'The clock is wrong but the radio is excellent.', tool: 'music', game: 'Carland', toolSize: 66, gameSize: 62,
  logo: p => dash('GGSOFT', p), gg: p => { const W = lay('GG', { h: 84, s: 21, gap: 9, w: 114 }); return { w: W.w, h: 84, b: solid(W, p.a) }; }, panel: { bg: '#24150F', text: '#F3E3C6', C: { ...c8, a: '#E3BE8E' } }, gamePanel: { bg: '#E3BE8E', text: '#24150F' },
  icon: s => { const W = lay('G', { h: 74, w: 82, s: 20 }); return R(0, 0, 160, 160, c8.bg) + (s > 40 ? strip(box(24, 24, 112, 112).reverse(), 3, 28, 7.4, [c8.x, c8.y, c8.z], 26, true) + at(48, 50, .78, solid(W, c8.a)) : s > 20 ? K(rail(box(14, 14, 132, 132), 0, true, 26), c8.y, 14) + at(38, 40, 1.04, solid(W, c8.a)) : at(16, 20, 1.56, solid(W, c8.a))); },
  banner: () => {
    let b = R(0, 0, 1500, 500, c8.bg) + R(0, 0, 1500, 40, c8.deep) + R(0, 460, 1500, 40, c8.deep) + at(60, 128, .86, dash('GGSOFT', c8).b);
    const dial = (x, r, lab, a, n) => [c8.x, c8.y, c8.z].map((c, i) => `<circle cx="${x}" cy="230" r="${r - i * 13}" fill="${i === 2 ? c8.deep : 'none'}" stroke="${c}" stroke-width="8"/>`).join('') + range(n, i => { const q = (-220 + i * 260 / (n - 1)) * Math.PI / 180, u = r - 42, v = u - (i % 2 ? 9 : 18); return K(`M${f(x + u * Math.cos(q))} ${f(230 + u * Math.sin(q))}L${f(x + v * Math.cos(q))} ${f(230 + v * Math.sin(q))}`, c8.a, 4); }).join('') + at(x, 230, 1, P(`M-7 0L0 ${-(r - 62)}L7 0Z`, c8.teal), a) + C(x, 230, 13, c8.a) + T(x, 230 + r * .42, 20, lab, eight.H, c8.a, 'text-anchor="middle"');
    b += dial(985, 150, 'km/h', 48, 21) + dial(1310, 150, 'bugs', -62, 13);
    b += R(850, 402, 600, 38, c8.deep, 8) + range(41, i => R(874 + i * 13.8, 410, 3, i % 5 ? 10 : 20, c8.z)).join('') + R(1212, 402, 6, 38, c8.teal);
    return b + T(66, 390, 27, 'Radio works, brakes are optional', eight.H, c8.a);
  },
};
