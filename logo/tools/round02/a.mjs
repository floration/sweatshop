// Round 2, concepts 1 to 8
import { f, R, C, P, K, T, at, fit, poly, box, ringD, line, clip, rng, range, mix } from '../lib.mjs';
import { rail, cham, lay, path, draw, solid, offs, railed, strip, first2, rest } from './core.mjs';

// ================= 1 COLOR BARS =================
const c1 = { bg: '#121216', text: '#F1ECDD', w: '#F1ECDD', y: '#F0C52E', c: '#3FB8BE', g: '#54AB4E', m: '#CC4F9E', r: '#DC3B2E' };
const k1 = ['w', 'y', 'c', 'g', 'm', 'r'];
const W1 = word => lay(word, { h: 190, s: 36, w: 112, gap: 6 });
const bars = (word, p, foot = true) => { const w = W1(word), n = word.length; return { w: w.w, h: foot ? 222 : 190, b: k1.slice(0, n).map((k, i) => solid(w, p[k], j => j === i)).join('') + (foot ? range(n, i => R(i * 118, 200, 112, 22, p[k1[n - 1 - i]])).join('') : '') }; };
export const one = {
  n: 1, from: 'from 1, refined', name: 'Color Bars', idea: 'A TV station that never signs off. The letters are the bars, and the strip below runs them backwards. From multiplayer64, twilight and DIALBALL.',
  H: 'Skyscraper-Bold', T: 'Cityplanner-Regular', caps: true, C: c1, light: '#F1ECDD', inkOn: '#121216', dark: '#121216', paperOn: '#F1ECDD',
  pal: [['off air', '#121216', 'background'], ['bone', '#F1ECDD', 'text'], ['signal', '#F0C52E', 'main'], ['cyan', '#3FB8BE', 'support'], ['magenta', '#CC4F9E', 'support'], ['red', '#DC3B2E', 'accent']],
  say: 'Stay tuned. The next game starts in five seconds.', tool: 'tracker', game: "DIALBALL '27", toolSize: 72, gameSize: 62, ggScale: 1.1,
  logo: p => bars('GGSOFT', p), gg: p => bars('GG', p, false), panel: { bg: '#2A2A33', text: '#F1ECDD', C: c1 }, gamePanel: { bg: '#F0C52E', text: '#121216' },
  icon: s => { const n = s > 40 ? 6 : 3, k = s > 40 ? k1.slice().reverse() : ['r', 'y', 'c'], w = 120 / n; return R(0, 0, 160, 160, c1.bg) + at(20, 14, 1, solid(lay('G', { h: 104, w: 120, s: 26 }), c1.w)) + k.map((q, i) => R(20 + i * w, 126, w, 22, c1[q])).join(''); },
  banner: () => {
    let b = R(0, 0, 1500, 500, c1.bg) + at(64, 118, 1.13, bars('GGSOFT', c1).b); const F = one.H, r = rng(3);
    const mon = (i, j, pic) => { const x = 930 + i * 182, y = 48 + j * 138; return R(x, y, 170, 126, '#2C2C34', 14) + `<svg x="${x + 9}" y="${y + 9}" width="152" height="108" viewBox="0 0 152 108">${pic}</svg>`; };
    const tx = (t, c, s = 50) => T(76, 54 + s * .36, s, t, F, c, 'text-anchor="middle"');
    b += mon(0, 0, k1.map((k, i) => R(i * 25.4, 0, 26, 78, c1[k]) + R(i * 25.4, 78, 26, 30, c1[k1[5 - i]])).join(''));
    b += mon(1, 0, R(0, 0, 152, 108, c1.r) + C(76, 54, 42, c1.w) + C(76, 54, 34, c1.r) + tx('3', c1.w, 54));
    b += mon(2, 0, R(0, 0, 152, 108, c1.c) + range(5, i => K(rail(box(12 + i * 11, 10 + i * 9, 128 - i * 22, 88 - i * 18), 0, true), i % 2 ? c1.w : c1.bg, 5)).join(''));
    b += mon(0, 1, R(0, 0, 152, 108, c1.y) + tx('READY?', c1.bg, 42));
    b += mon(1, 1, R(0, 0, 152, 108, '#2F6A2B') + range(13, i => { const h = 14 + 80 * Math.abs(Math.sin(i * .9 + .7)); return R(8 + i * 10.6, 98 - h, 7.5, h, i % 3 === 1 ? c1.y : c1.w); }).join(''));
    b += mon(2, 1, R(0, 0, 152, 108, '#55585E') + range(520, () => R(r() * 152, r() * 108, 5, 3, r() < .5 ? '#D8DADD' : '#1C1D21')).join(''));
    b += mon(0, 2, R(0, 0, 152, 108, c1.bg) + range(9, i => R(0, i * 12, 152, 6, c1[k1[i % 6]])).join(''));
    b += mon(1, 2, R(0, 0, 152, 108, c1.w) + C(76, 54, 44, c1.bg) + C(76, 54, 30, c1.w) + C(76, 54, 15, c1.r));
    b += mon(2, 2, R(0, 0, 152, 108, c1.m) + tx('CH 6', c1.w, 46));
    return b;
  },
};

// ================= 2 THREE RAILS =================
const c2 = { bg: '#E8E3D3', text: '#1D1C1A', main: '#B3321F', ochre: '#C98A1B', blue: '#1E4A78', green: '#1F5A4C', a: '#1D1C1A', gg: '#B3321F' };
const W2 = word => lay(word, { s: 26, gap: 7 });
const rails2 = (word, p) => { const w = W2(word); return { w: w.w, h: 100, b: railed(w, 3, 6.6, p.gg, first2) + solid(w, p.a, rest) }; };
export const two = {
  n: 2, from: 'from 10, refined', name: 'Three Rails', idea: 'The mail order catalog of a company from 1974. The rails are heavier now, and GG weighs the same as SOFT. From ggtracker and flie.',
  H: 'CornerOffice-Bold', T: 'CornerOffice-Regular', C: c2, light: '#E8E3D3', inkOn: '#1D1C1A', dark: '#1D1C1A', paperOn: '#E8E3D3',
  pal: [['paper', '#E8E3D3', 'background'], ['ink', '#1D1C1A', 'text'], ['red', '#B3321F', 'main'], ['ochre', '#C98A1B', 'accent'], ['blue', '#1E4A78', 'support'], ['green', '#1F5A4C', 'support']],
  say: 'Order by number. Delivery takes as long as the download.', tool: 'tracker', game: 'Flie', toolSize: 60, gameSize: 62,
  logo: p => rails2('GGSOFT', p), gg: p => rails2('GG', p), panel: { bg: '#1E4A78', text: '#E8E3D3', C: { ...c2, bg: '#1E4A78', gg: '#E9B04A' } },
  icon: s => { const w = lay('G', { s: s > 40 ? 27 : 26 }); return R(0, 0, 160, 160, c2.main) + (s > 40 ? at(22, 22, 1.16, railed(w, 3, 6.6, c2.bg)) : s > 20 ? at(16, 16, 1.28, railed(w, 2, 9.5, c2.bg)) : at(20, 20, 1.2, solid(w, c2.bg))); },
  banner: () => {
    const tile = (i, j, bg, b) => `<svg x="${750 + i * 250}" y="${j * 250}" width="250.5" height="250.5" viewBox="0 0 250 250">${R(0, 0, 250, 250, bg)}${b}</svg>`, S = (pts, c, r, cl) => strip(pts, 3, 56, 13, c, r, cl);
    let b = R(0, 0, 1500, 500, c2.bg) + at(62, 158, 1.038, rails2('GGSOFT', c2).b);
    b += tile(0, 0, c2.main, S([[125, 262], [125, 130], [-20, 130]], c2.bg) + S([[270, 58], [125, 58], [125, 102]], c2.bg));
    b += tile(1, 0, c2.ochre, [86, 65, 44, 23].map((r, i) => i < 3 ? C(125, 125, r, 'none', `stroke="${c2.a}" stroke-width="13"`) : C(125, 125, 12, c2.a)).join(''));
    b += tile(2, 0, c2.blue, S([[-20, 180], [62, 180], [62, 70], [188, 70], [188, 180], [270, 180]], c2.bg, 40));
    b += tile(0, 1, c2.green, S(box(66, 66, 118, 118).slice().reverse(), c2.ochre, 0, true) + R(110, 110, 30, 30, c2.ochre));
    b += tile(1, 1, c2.bg, S([[190, 262], [190, 118], [125, 60], [60, 118], [60, 262]], c2.main));
    b += tile(2, 1, c2.a, S([[-20, 66], [125, 66], [125, 184], [270, 184]], c2.ochre));
    b += R(62, 60, 626, 5, c2.a) + T(62, 104, 27, 'Catalog No. 2', two.H, c2.a) + T(688, 104, 27, '2026', two.H, c2.a, 'text-anchor="end"');
    return b + R(62, 316, 626, 5, c2.a) + T(62, 362, 25, 'Tools for drawing, carving and noise', two.H, c2.a) + T(62, 396, 22, 'Games for the rest of the evening', two.T, c2.a) + [c2.main, c2.ochre, c2.blue].map((c, i) => R(62, 426 + i * 14, 626, 8, c)).join('');
  },
};

// ================= 3 CEILING RAIL =================
const c3 = { bg: '#1D4F9C', text: '#F6EFDC', main: '#F6EFDC', a: '#F6EFDC', gg: '#FFC94D', deep: '#133870', red: '#E4553A' };
// The letters without their tops: a shared beam replaces those.
const hang = { G: (w, h, s) => [[[w - s / 2, s], [w - s / 2, h * .37]], [[s / 2, s], [s / 2, h - s / 2], [w - s / 2, h - s / 2], [w - s / 2, h * .47 + s / 2], [w * .5, h * .47 + s / 2]]],
  S: (w, h, s) => [[[s / 2, s], [s / 2, h / 2], [w - s / 2, h / 2], [w - s / 2, h - s / 2], [0, h - s / 2]]], O: (w, h, s) => [[[s / 2, s], [s / 2, h - s / 2], [w - s / 2, h - s / 2], [w - s / 2, s]]],
  F: (w, h, s) => [[[s / 2, s], [s / 2, h]], [[s, h / 2], [w * .86, h / 2]]], T: (w, h, s) => [[[w / 2, s], [w / 2, h]]] };
const ceil = (word, p, tail = 34, h = 120, s = 25, t = 5.6, n = 3) => { let x = tail, b = ''; const wd = { G: 98, S: 88, O: 96, F: 78, T: 92 };
  for (const l of word) { b += at(x, 0, 1, hang[l](wd[l], h, s).map(q => strip(q, n, s, t, l === 'G' ? p.gg : p.a)).join('')); x += wd[l] + 20; }
  const w = x - 20 + tail; return { w, h, b: strip([[0, s / 2], [w, s / 2]], n, s, t, p.a) + b }; };
export const three = {
  n: 3, from: 'from 10, pushed', name: 'Ceiling Rail', idea: 'One set of three rails runs along the ceiling and never stops. The letters hang from it. From HEARTWOOD, SPAK and flie.',
  H: 'TinRoof-Bold', T: 'Spreadsheet-Regular', C: c3, light: '#F6EFDC', inkOn: '#1D4F9C', dark: '#133870', paperOn: '#F6EFDC',
  pal: [['enamel', '#1D4F9C', 'background'], ['cream', '#F6EFDC', 'text, main'], ['lamp', '#FFC94D', 'accent'], ['night', '#133870', 'support'], ['signal', '#E4553A', 'support']],
  say: 'Mind your head. Everything here is hung up properly.', tool: 'scapes', game: 'Heartwood', toolSize: 62, gameSize: 56,
  logo: p => ceil('GGSOFT', p), gg: p => ceil('GG', p, 0), panel: { bg: '#133870', text: '#F6EFDC', C: { ...c3, a: '#FFC94D' } }, gamePanel: { bg: '#F6EFDC', text: '#133870' },
  icon: s => { const [n, t] = s > 40 ? [3, 6.6] : s > 20 ? [2, 10] : [1, 25], S = q => n > 1 ? strip(q, n, 27, t, c3.gg) : K(rail(q), c3.gg, 25); return R(0, 0, 160, 160, c3.bg) + at(24, 18, 1.12, hang.G(100, 112, 27).map(S).join('')) + at(0, 18, 1.12, n > 1 ? strip([[0, 13.5], [143, 13.5]], n, 27, t, c3.a) : R(0, 0, 143, 27, c3.a)); },
  banner: () => {
    let b = R(0, 0, 1500, 500, c3.bg) + R(0, 418, 1500, 82, c3.deep); const S = (q, c = c3.a) => strip(q, 3, 34, 7.6, c), o = ceil('GGSOFT', c3, 60, 120, 25, 5.6);
    b += at(0, 70, 1.36, o.b); const x = o.w * 1.36;
    b += S([[x - 2, 87], [1482, 87], [1482, 520]]);
    // things on the same rail
    b += S([[1020, 104], [1020, 190]], c3.gg) + P('M960 262L992 190H1048L1080 262Z', c3.gg) + P('M960 262H1080L1130 418H910Z', c3.gg, 'opacity=".18"');
    b += S([[1230, 104], [1230, 172]], c3.red) + strip([[1172, 189], [1172, 305], [1288, 305], [1288, 189]], 3, 34, 7.6, c3.red, 0, true) + R(1213, 230, 34, 34, c3.red);
    b += S([[1392, 104], [1392, 270], [1350, 270], [1350, 340], [1410, 340]], c3.a);
    b += S([[-20, 384], [180, 384], [180, 338], [330, 338], [330, 384], [700, 384], [700, 320], [820, 320], [820, 384], [1482, 384]].map(([a, c]) => [a, c + 34]), c3.a);
    return b + T(60, 478, 24, 'ONE RAIL, EVERY ROOM', three.H, c3.a);
  },
};

// ================= 4 RUMPUS ROOM =================
const c4 = { bg: '#E3A02C', text: '#3A1D14', main: '#3A1D14', brick: '#B93B1E', cream: '#FBEBC8', a: '#3A1D14', b: '#B93B1E', c: '#FBEBC8' };
const W4 = word => lay(word, { h: 104, s: 26, r: 17, gap: 8, w: { G: 104, S: 98, O: 104, F: 88, T: 98 } });
const den = (word, p) => { const w = W4(word); return { w: w.w, h: 104, b: p.mono ? railed(w, 3, 6.2, p.a) : [['a', 8.67], ['b', 0], ['c', -8.67]].map(([k, d]) => draw(w, d, 9, p[k])).join('') }; };
export const four = {
  n: 4, from: 'from 10, pushed', name: 'Rumpus Room', idea: 'The rails got comfortable: round corners, three warm stripes, no gaps. A basement with a hi-fi in it. From ggmusic, gginstruments and CARLAND.',
  H: 'WarmMilk-Bold', T: 'LifeSim-Regular', C: c4, light: '#FBEBC8', inkOn: '#3A1D14', dark: '#3A1D14', paperOn: '#FBEBC8',
  pal: [['mustard', '#E3A02C', 'background'], ['walnut', '#3A1D14', 'text, main'], ['brick', '#B93B1E', 'accent'], ['cream', '#FBEBC8', 'support'], ['moss', '#6B6A2C', 'support']],
  say: 'Shoes off, volume up, somebody bring the good chair.', tool: 'music', game: 'Carland', toolSize: 66, gameSize: 62, ggScale: 1.05,
  logo: p => den('GGSOFT', p), gg: p => den('GG', p), panel: { bg: '#FBEBC8', text: '#3A1D14', C: { ...c4, c: '#E3A02C' } }, gamePanel: { bg: '#B93B1E', text: '#FFF6E2' },
  icon: s => { const w = lay('G', { h: 116, w: 116, s: 30, r: 19 }); return R(0, 0, 160, 160, c4.bg) + at(22, 22, 1, s > 20 ? [['a', 10], ['b', 0], ['c', -10]].map(([k, d]) => draw(w, d, 10.4, c4[k])).join('') : solid(w, c4.a)); },
  banner: () => {
    let b = R(0, 0, 1500, 500, c4.bg); const cols = [c4.a, c4.b, c4.c, '#6B6A2C'], S = (q, r, t = 24) => cols.map((c, i) => K(rail(q, (1.5 - i) * t, false, r), c, t + .6)).join('');
    b += S([[-40, 440], [860, 440], [860, 100], [1120, 100], [1120, 390], [1540, 390]], 110);
    b += C(1310, 170, 118, c4.a) + [100, 84, 68].map((r, i) => C(1310, 170, r, 'none', `stroke="${i % 2 ? '#5A3324' : '#6E4430'}" stroke-width="3"`)).join('') + C(1310, 170, 42, c4.b) + C(1310, 170, 7, c4.c);
    b += at(70, 118, 1.13, den('GGSOFT', c4).b) + T(72, 296, 30, 'Side one plays forever', four.H, c4.a);
    return b;
  },
};

// ================= 5 COPPER =================
const c5 = { bg: '#0E3B2E', text: '#EFE9D2', main: '#E2A45C', a: '#E2A45C', gg: '#E2A45C', mask: '#155343', silk: '#EFE9D2', dark: '#08241C', hole: '#0E3B2E' };
const trace = (word, p, n = 3, t = 4.4, s = 25) => { const w = lay(word, { s, h: 108, gap: 14, w: { G: 100, S: 92, O: 98, F: 84, T: 92 } }); let b = '';
  for (const q of w.L) for (const [pts, cl] of q.P) { const z = cham(pts, 14, cl), end = i => { const [a, c] = i ? [z.at(-2), z.at(-1)] : [z[1], z[0]], l = Math.hypot(c[0] - a[0], c[1] - a[1]); return [c, [(c[0] - a[0]) / l, (c[1] - a[1]) / l]]; };
    const inner = q.l === 'F' || q.l === 'T'; b += at(q.x, 0, 1, strip(z, n, s, t, q.l === 'G' ? p.gg : p.a, 0, cl) + (cl ? '' : [0, 1].map(i => { if (i && inner && pts.length === 2 && pts[1][1] !== s / 2) return ''; const [e, d] = end(i); if (inner && pts.length === 2 && ((q.l === 'F' && i) || (q.l === 'T' && !i && pts[0][1] === s))) return ''; return offs(n, s, t).map(o => { const x = e[0] - d[1] * o - d[0] * 2, y = e[1] + d[0] * o - d[1] * 2; return C(x, y, t * .98, q.l === 'G' ? p.gg : p.a) + C(x, y, t * .4, p.hole); }).join(''); }).join(''))); }
  return { w: w.w + 8, h: 116, b: at(4, 4, 1, b) }; };
export const five = {
  n: 5, from: 'from 10, pushed', name: 'Copper', idea: 'The rails as copper traces, corners cut at 45 degrees, a solder pad at every end. From ggshaders, BIGBOX and the love of old hardware.',
  H: 'Telemetry-Bold', T: 'Telemetry-Regular', C: c5, light: '#EFE9D2', inkOn: '#0E3B2E', dark: '#08241C', paperOn: '#E2A45C',
  pal: [['board', '#0E3B2E', 'background'], ['silk', '#EFE9D2', 'text'], ['copper', '#E2A45C', 'main'], ['mask', '#155343', 'support'], ['chip', '#08241C', 'support'], ['lamp', '#E8513A', 'accent']],
  say: 'No user serviceable parts inside. Open it anyway.', tool: 'shaders', game: 'BigBox', toolSize: 58, gameSize: 62,
  logo: p => trace('GGSOFT', p), gg: p => trace('GG', p), panel: { bg: '#08241C', text: '#EFE9D2', C: { ...c5, hole: '#08241C' } }, gamePanel: { bg: '#E2A45C', text: '#08241C' },
  icon: s => R(0, 0, 160, 160, c5.bg) + (s > 40 ? at(18, 14, 1.14, trace('G', c5, 3, 5, 27).b) : at(18, 13, 1.24, K(rail(cham(lay('G', { h: 108, s: 26 }).L[0].P[0][0], 14)), c5.a, s > 20 ? 24 : 26))),
  banner: () => {
    let b = R(0, 0, 1500, 500, c5.bg) + range(38, i => range(13, j => C(20 + i * 40, 10 + j * 40, 1.6, c5.mask)).join('')).join(''); const cu = c5.a, tr = (q, n = 3, c = cu, s = 25) => strip(cham(q, 22), n, s, 4.4, c);
    const chip = (x, y, w, h, t, n) => range(n, i => R(x + 14 + i * (w - 28) / (n - 1) - 5, y - 12, 10, h + 24, '#C9C3AE')).join('') + R(x, y, w, h, c5.dark, 5) + C(x + 16, y + h - 16, 5, c5.mask) + T(x + w / 2, y + h / 2 + 8, 22, t, five.H, c5.silk, 'text-anchor="middle"');
    b += tr([[-20, 60], [420, 60], [420, 118]]) + tr([[640, -20], [640, 118]]) + tr([[-20, 440], [300, 440], [300, 360]]) + tr([[520, 360], [520, 430], [980, 430], [980, 330], [1052, 330]]) + tr([[780, 160], [900, 160], [900, 90], [1052, 90]]) + tr([[790, 250], [1052, 250]], 3) + tr([[1300, 90], [1420, 90], [1420, 250], [1520, 250]]) + tr([[1300, 330], [1360, 330], [1360, 460], [1520, 460]]);
    b += R(52, 132, 740, 214, c5.bg) + K(rail(box(62, 142, 720, 194), 0, true), c5.silk, 2.4) + at(94, 172, 1.02, trace('GGSOFT', c5).b) + T(98, 324, 20, 'REV 2   MADE BY TWO PEOPLE', five.H, c5.silk);
    b += chip(1050, 54, 252, 78, 'GG-SOUND', 9) + chip(1050, 212, 252, 78, 'GG-PAINT', 9) + chip(1050, 368, 252, 78, 'GG-DICE', 9);
    return b + [0, 1, 2].map(i => C(1440, 330 + i * 34, 11, i ? c5.mask : '#E8513A') + C(1440, 330 + i * 34, 11, 'none', `stroke="${c5.silk}" stroke-width="2.4"`)).join('');
  },
};

// ================= 6 FINE PRINT =================
const c6 = { bg: '#F4F2EC', text: '#141414', main: '#141414', a: '#141414', gg: '#D1281C', thin: '#141414' };
const lines = (x, y, w, h, pitch, t, c) => { const n = Math.round(h / pitch); return P(range(n, i => `M${f(x)} ${f(y + (i + .5) * pitch - t / 2)}h${f(w)}v${f(t)}h${f(-w)}z`).join(''), c); };
// strokes as an area to clip to
const area = (W, pick) => { const h = W.s / 2, o = []; W.L.forEach((q, i) => { if (!pick(i)) return; for (const [p, c] of q.P) { const m = p.length; for (let k = 0; k < (c ? m : m - 1); k++) { const a = p[k], b = p[(k + 1) % m], v = a[0] === b[0], e0 = !c && k === 0 ? 0 : h, e1 = !c && k === m - 2 ? 0 : h, s = Math.sign(v ? b[1] - a[1] : b[0] - a[0]), A = (v ? a[1] : a[0]) - s * e0, B = (v ? b[1] : b[0]) + s * e1, lo = Math.min(A, B), hi = Math.max(A, B); o.push(v ? `M${f(q.x + a[0] - h)} ${f(lo)}h${W.s}V${f(hi)}h${-W.s}z` : `M${f(q.x + lo)} ${f(a[1] - h)}H${f(q.x + hi)}v${W.s}H${f(q.x + lo)}z`); } } }); return o.join(''); };
const W6 = lay('GGSOFT', { h: 100, s: 25, gap: 12 });
const print6 = (W, p, m = 20, pitch = 5, th = 3.9) => { const w = W.w + 2 * m, h = 100 + 2 * m; return { w, h, b: lines(0, 0, w, h, pitch, .8, p.thin) + at(m, m, 1, clip(area(W, first2), lines(0, 0, W.w, 100, pitch, th, p.gg), 'nonzero') + clip(area(W, rest), lines(0, 0, W.w, 100, pitch, th, p.a), 'nonzero')) }; };
export const six = {
  n: 6, from: 'from 10, pushed', name: 'Fine Print', idea: 'Only level lines. Where they get thick there is a letter, where they stay thin there is paper. From ggtexture, caustica and ggtracker.',
  H: 'Grandstand-Bold', T: 'Plainspoken-Regular', numFont: 'Plainspoken-Regular', caps: true, C: c6, light: '#F4F2EC', inkOn: '#141414', dark: '#141414', paperOn: '#F4F2EC',
  pal: [['paper', '#F4F2EC', 'background'], ['black', '#141414', 'text, main'], ['red', '#D1281C', 'accent'], ['gray', '#A9A69D', 'support'], ['sand', '#DAD4C4', 'support']],
  say: 'Please read the lines. There is nothing between them.', tool: 'texture', game: 'CAUSTICA', toolSize: 42, gameSize: 50,
  logo: p => print6(W6, p), gg: p => { const W = lay('GG', { h: 100, s: 25, gap: 12 }); return { w: W.w, h: 100, b: clip(area(W, () => true), lines(0, 0, W.w, 100, 10, 7.4, p.gg), 'nonzero') }; }, panel: { bg: '#DAD4C4', text: '#141414', C: c6 },
  icon: s => { const W = lay('G', { s: 26 }); return R(0, 0, 160, 160, c6.bg) + (s > 40 ? lines(0, 0, 160, 160, 10, 1.4, c6.a) + clip(area(W, () => true).replace(/-?[\d.]+/g, n => f(n * 1.2)), lines(0, 0, 120, 120, 10, 7.8, c6.gg), 'nonzero').replace('<g ', '<g transform="translate(20 20)" ').replace(/(<g transform[^>]*?) clip-path="([^"]+)">/, '$1><g clip-path="$2">') + '</g>' : at(16, 16, 1.28, s > 20 ? clip(area(W, () => true), lines(0, 0, 100, 100, 100 / 8, 9.6, c6.gg), 'nonzero') : solid(W, c6.gg))); },
  banner: () => {
    let b = R(0, 0, 1500, 500, c6.bg) + lines(0, 0, 1500, 500, 10, 1.4, c6.a); const thick = (d, t, c, r) => clip(d, lines(0, 0, 1500, 500, 10, t, c), r);
    b += thick(ringD(1210, 170, 120), 6.6, c6.gg);
    b += thick('M700 500L960 300L1090 390L1270 250L1500 420V500Z', 4.4, c6.a) + thick('M860 500L1120 400L1260 450L1420 370L1500 410V500Z', 8, c6.a) + thick('M0 440H1500V500H0Z', 8, c6.a);
    const s = 1.4, W = W6; b += at(70, 150, 1, [[first2, c6.gg], [rest, c6.a]].map(([k, c]) => `<g>${clip(area(W, k).replace(/-?[\d.]+/g, n => f(n * s)), lines(0, 0, 900, 140, 10, 8, c), 'nonzero')}</g>`).join(''));
    return b + R(66, 352, 420, 46, c6.bg) + T(72, 385, 26, 'NOTHING BUT LINES', six.H, c6.a);
  },
};

// ================= 7 TEST CARD =================
const c7 = { bg: '#C4C3BC', text: '#141417', ink: '#141417', w: '#F4F1E6', y: '#EFC52F', c: '#38B4C2', g: '#4FA548', m: '#C9479A', r: '#D93A2B', b: '#2B45A8', a: '#141417' };
const k7 = ['w', 'y', 'c', 'g', 'm', 'r'];
const card = (word, p) => { const n = word.length, w = lay(word, { h: 150, s: 27, w: 84, gap: 36 }), W = n * 120, ks = n > 2 ? k7 : ['y', 'r'], mo = p.mono, g = mo ? 4 : 0; let b = '';
  ks.forEach((k, i) => { b += R(i * 120, 0, 120 - (i < n - 1 ? g : 0), 194, p[k]); }); b += at(18 - g / 2, 22, 1, solid(w, mo ? p.bg : p.ink));
  if (n > 2) b += ['b', 'ink', 'm', 'ink', 'c', 'ink'].map((k, i) => mo && k === 'ink' ? '' : R(i * 120, 194 + g, 120 - g, 26, p[k])).join('') + (mo ? '' : range(12, i => R(i * 60, 220, 60.3, 40, mix('#141417', '#F4F1E6', i / 11))).join(''));
  return { w: W, h: n > 2 ? (mo ? 224 : 260) : 194, b }; };
export const seven = {
  n: 7, from: 'from 1, pushed', name: 'Test Card', idea: 'The whole test card is the logo, and the letters are cut out of it. What the TV shows when nobody is looking. From twilight and multiplayer64.',
  H: 'TightSqueeze-Bold', T: 'StationClock-Regular', caps: true, C: c7, light: '#F4F1E6', inkOn: '#141417', dark: '#141417', paperOn: '#F4F1E6',
  pal: [['screen', '#C4C3BC', 'background'], ['black', '#141417', 'text, main'], ['yellow', '#EFC52F', 'support'], ['cyan', '#38B4C2', 'support'], ['magenta', '#C9479A', 'support'], ['red', '#D93A2B', 'accent']],
  say: 'Do not adjust your set. We are adjusting it for you.', tool: 'desk', game: 'TWILIGHT', toolSize: 74, gameSize: 66, ggScale: 1.35, ggGap: 12,
  logo: p => card('GGSOFT', p), gg: p => card('GG', p), panel: { bg: '#F4F1E6', text: '#141417', C: c7 }, gamePanel: { bg: '#141417', text: '#EFC52F' },
  icon: s => ['y', 'c', 'r'].map((k, i) => R(i * 53.4, 0, 54, s > 40 ? 136 : 160, c7[k])).join('') + (s > 40 ? range(8, i => R(i * 20, 136, 20.3, 24, mix('#141417', '#F4F1E6', i / 7))).join('') : '') + at(26, s > 40 ? 18 : 22, 1, solid(lay('G', { h: s > 40 ? 100 : 116, w: 108, s: s > 40 ? 25 : 29 }), c7.ink)),
  banner: () => {
    let b = R(0, 0, 1500, 500, '#85857F') + range(31, i => R(i * 50 - 1, 0, 2, 500, '#F4F1E6')).join('') + range(11, i => R(0, i * 50 - 1, 1500, 2, '#F4F1E6')).join(''); const L = card('GGSOFT', c7);
    b += range(30, i => i % 2 ? R(i * 50, 0, 50, 25, c7.ink) + R(i * 50, 475, 50, 25, c7.ink) : R(i * 50, 0, 50, 25, c7.w) + R(i * 50, 475, 50, 25, c7.w)).join('');
    const cl = clip(ringD(750, 250, 236), R(500, 0, 500, 500, c7.w) + R(500, 370, 500, 130, c7.ink) + R(500, 60, 500, 70, c7.b)); b += C(750, 250, 244, c7.w) + cl;
    for (const x of [180, 1320]) b += C(x, 250, 128, c7.w) + clip(ringD(x, 250, 120), range(16, i => R(x - 120 + i * 15, 130, 7.5, 240, c7.ink)).join('') + R(x - 120, 220, 240, 60, x < 700 ? c7.r : c7.c)) + C(x, 250, 22, c7.w);
    b += at(750 - 316, 136, 632 / L.w, L.b); return b + T(750, 108, 36, 'CHANNEL GG', seven.H, c7.w, 'text-anchor="middle"') + T(750, 428, 30, 'BACK IN A MINUTE', seven.H, c7.w, 'text-anchor="middle"');
  },
};

// ================= 8 OVERPRINT =================
const c8 = { bg: '#FBFAF5', text: '#1E2A5A', r: '#F0503C', y: '#FFCB1F', b: '#2F7DD1', g: '#3DB08A', m: '#F07FB0', o: '#F0503C', main: '#F0503C' };
const k8 = ['r', 'y', 'b', 'o', 'g', 'm'], mul = 'style="mix-blend-mode:multiply"';
const inks = (word, p) => { const W = lay(word, { s: 24.5, gap: p.mono ? 6 : -15, w: { G: 112, S: 104, O: 112, F: 92, T: 104 } }); return { w: W.w, h: 100, b: `<g style="isolation:isolate">${W.L.map((q, i) => `<g ${mul}>${solid(W, p[k8[i]], j => j === i)}</g>`).join('')}</g>` }; };
export const eight = {
  n: 8, from: 'from 1, pushed', name: 'Overprint', idea: 'The color bars moved together until they overlap, printed in see-through inks. Every overlap makes a new color. From ggpaint, ggcanvas and zeggle.',
  H: 'CommonGround-Bold', T: 'OpenWindow-Regular', C: c8, light: '#FBFAF5', inkOn: '#1E2A5A', dark: '#1E2A5A', paperOn: '#FBFAF5',
  pal: [['paper', '#FBFAF5', 'background'], ['overlap', '#1E2A5A', 'text'], ['red ink', '#F0503C', 'main'], ['yellow ink', '#FFCB1F', 'accent'], ['blue ink', '#2F7DD1', 'support'], ['pink ink', '#F07FB0', 'support']],
  say: 'Print it twice and call the mistake a third color.', tool: 'paint', game: 'Zeggle', toolSize: 66, gameSize: 62,
  logo: p => inks('GGSOFT', p), gg: p => inks('GG', p), panel: { bg: '#FFFFFF', text: '#1E2A5A', C: c8 }, gamePanel: { bg: '#1E2A5A', text: '#FFCB1F' },
  icon: s => { const W = lay('G', { w: 104, s: 25 }); return R(0, 0, 160, 160, c8.bg) + `<g style="isolation:isolate">` + (s > 20 ? `<g ${mul}>${at(12, 12, 1.12, solid(W, c8.r))}</g><g ${mul}>${at(32, 36, 1.12, solid(W, s > 40 ? c8.y : '#FFDA5C'))}</g>` : at(16, 18, 1.24, solid(W, c8.r))) + '</g>'; },
  banner: () => {
    const g = b => `<g ${mul}>${b}</g>`; let b = '<g style="isolation:isolate">' + R(0, 0, 1500, 500, c8.bg);
    b += g(C(1010, 170, 190, c8.y)) + g(C(1230, 330, 210, c8.m)) + g(R(1090, 40, 130, 420, c8.b)) + g(P('M900 470L1120 110L1340 470Z', c8.g)) + g(R(960, 250, 540, 90, c8.r)) + g(C(1420, 90, 120, c8.y)) + g(K(rail([[-20, 430], [860, 430]]), c8.y, 46)) + g(K(rail([[-20, 452], [760, 452]]), c8.m, 46)) + g(R(120, 380, 46, 140, c8.b)) + g(R(150, 360, 46, 160, c8.r));
    const L = inks('GGSOFT', c8); return b + at(76, 128, 1.29, L.b) + '</g>' + T(80, 316, 30, 'Five inks, no plan', eight.H, c8.text);
  },
};
