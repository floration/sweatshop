// Round 2, concepts 9 to 16
import { f, R, C, P, K, T, at, poly, box, ringD, line, clip, rng, range, mix } from '../lib.mjs';
import { rail, lay, path, draw, solid, offs, railed, strip, first2, rest } from './core.mjs';

// ================= 9 IN THE RED =================
const c9 = { bg: '#14160E', text: '#EDEBD8', main: '#7CC243', lo: '#7CC243', mid: '#F2C230', hi: '#E8432E', a: '#7CC243', off: '#24281A' };
// Letters on a grid of level meter segments, 5 columns and 12 rows each.
const SEG = { G: ['#####', '#####', '##.##', '##...', '##...', '##.##', '##.##', '##.##', '##..#', '##..#', '#####', '#####'], S: ['#####', '#####', '##.##', '##...', '##...', '#####', '#####', '...##', '...##', '##.##', '#####', '#####'],
  O: ['#####', '#####', '##.##', '##.##', '##.##', '##.##', '##.##', '##.##', '##.##', '##.##', '#####', '#####'], F: ['#####', '#####', '##...', '##...', '##...', '####.', '####.', '##...', '##...', '##...', '##...', '##...'], T: ['#####', '#####', '.###.', '.###.', '.###.', '.###.', '.###.', '.###.', '.###.', '.###.', '.###.', '.###.'] };
SEG.G[8] = SEG.G[9] = '##.##';
const lvl = (y, n = 12) => y < n * .25 ? 'hi' : y < n * .5 ? 'mid' : 'lo';
const meter = (word, p, dim = !p.mono) => { const cw = 21, rh = 12.5; let b = ''; [...word].forEach((l, i) => { for (let y = 0; y < 12; y++) { const X = i * 6 * cw; if (dim) b += range(5, x => SEG[l][y][x] === '#' ? '' : R(X + x * cw, y * rh, cw - 2, rh - 3, p.off)).join(''); let x = 0; while (x < 5) { if (SEG[l][y][x] !== '#') { x++; continue; } b += R(X + x * cw, y * rh, cw - 2, rh - 3, p[lvl(y)]); x++; } } }); return { w: word.length * 6 * cw - cw - 2, h: 147, b }; };
export const nine = {
  n: 9, from: 'from 1, pushed', name: 'In The Red', idea: 'The color bars laid on their side as a level meter: green is fine, yellow is loud, red is the good part. From ggtracker, gginstruments and ggmusic.',
  H: 'ExoPanel-Bold', T: 'Spreadsheet-Regular', caps: true, C: c9, light: '#EDEBD8', inkOn: '#14160E', dark: '#14160E', paperOn: '#EDEBD8',
  pal: [['rack', '#14160E', 'background'], ['label', '#EDEBD8', 'text'], ['fine', '#7CC243', 'main'], ['loud', '#F2C230', 'support'], ['red', '#E8432E', 'accent'], ['unlit', '#24281A', 'support']],
  say: 'If the needle does not move, hit it harder.', tool: 'instruments', game: 'DUEL', toolSize: 38, gameSize: 62, ggScale: 1.2,
  logo: p => meter('GGSOFT', p), gg: p => meter('GG', p, false), panel: { bg: '#24281A', text: '#EDEBD8', C: c9 }, gamePanel: { bg: '#E8432E', text: '#14160E' },
  icon: s => R(0, 0, 160, 160, c9.bg) + (s > 40 ? at(22, 20, 1, range(12, y => range(5, x => R(x * 23.6, y * 10.1, 21.6, 7.6, SEG.G[y][x] === '#' ? c9[lvl(y)] : c9.off)).join('')).join('')) : at(18, 16, 1.24, clip(poly([[0, 0], [100, 0], [100, 32], [72, 32], [72, 24], [28, 24], [28, 78], [72, 78], [72, 62], [50, 62], [50, 43], [100, 43], [100, 104], [0, 104]]), R(0, 0, 100, 34, c9.hi) + R(0, 34, 100, 34, c9.mid) + R(0, 68, 100, 40, c9.lo)))),
  banner: () => {
    let b = R(0, 0, 1500, 500, c9.bg); const n = 26; const amp = i => { const x = i / 49; return .16 + .5 * Math.exp(-(((x - .1) / .07) ** 2)) + .34 * Math.exp(-(((x - .32) / .09) ** 2)) * .6 + .86 * Math.exp(-(((x - .76) / .06) ** 2)) + .55 * Math.exp(-(((x - .9) / .05) ** 2)) + .1 * Math.sin(i * 2.4); };
    range(50, i => { const top = n - Math.round(Math.min(.98, amp(i)) * n); range(n, y => { const lit = y >= top; b += R(i * 30 + 3, y * 19 + 4, 25, 13, lit ? c9[lvl(y, n)] : c9.off, 0, lit && i < 31 ? 'opacity=".28"' : ''); }); });
    return b + R(58, 118, 846, 232, c9.bg) + at(82, 142, 1.08, meter('GGSOFT', c9).b) + T(84, 336, 26, 'PEAKS AT MIDNIGHT', nine.H, c9.text);
  },
};

// ================= 10 COLOR RAILS =================
const c10 = { bg: '#10203F', text: '#F3EDDD', main: '#F0C234', a: '#E5432F', b: '#F0C234', c: '#45BFC6' };
const abc = p => [p.a, p.b, p.c];
const W10 = word => lay(word, { h: 104, s: 27, gap: 11, w: { G: 106, S: 100, O: 106, F: 92, T: 102 } });
const crail = (word, p) => { const w = W10(word); return { w: w.w, h: 104, b: railed(w, 3, 7, abc(p)) }; };
export const ten = {
  n: 10, from: '10 x 1', name: 'Color Rails', idea: 'The three rails from 10 drawn in the signal colors from 1: red outside, yellow in the middle, cyan inside. From LIQUIDUS, awalk and ggshaders.',
  H: 'NebulaSoft-Bold', T: 'Plainspoken-Regular', C: c10, light: '#F3EDDD', inkOn: '#10203F', dark: '#10203F', paperOn: '#F3EDDD',
  pal: [['navy', '#10203F', 'background'], ['bone', '#F3EDDD', 'text'], ['yellow', '#F0C234', 'main'], ['red', '#E5432F', 'accent'], ['cyan', '#45BFC6', 'support'], ['dusk', '#1D3566', 'support']],
  say: 'Follow the yellow one. The other two are decoys.', tool: 'shaders', game: 'Liquidus', toolSize: 54, gameSize: 58, ggScale: 1.1,
  logo: p => crail('GGSOFT', p), gg: p => crail('GG', p), panel: { bg: '#1D3566', text: '#F3EDDD', C: c10 },
  icon: s => { const w = lay('G', { h: 116, w: 116, s: 31 }); return R(0, 0, 160, 160, c10.bg) + at(22, 22, 1, s > 20 ? railed(w, 3, s > 40 ? 8 : 10.4, abc(c10)) : solid(w, c10.b)); },
  banner: () => {
    let b = R(0, 0, 1500, 500, c10.bg); const S = (q, cl) => strip(q, 3, 58, 14, abc(c10), 0, cl), sq = (x, y, h) => S([[x - h, y - h], [x - h, y + h], [x + h, y + h], [x + h, y - h]], true);
    b += S([[-40, 60], [900, 60], [900, 440], [1180, 440], [1180, 60], [1540, 60]]) + S([[-40, 440], [800, 440], [800, 520]]) + sq(1040, 190, 60) + S([[1540, 160], [1280, 160], [1280, 440], [1540, 440]]) + S([[1540, 260], [1380, 260], [1380, 340], [1540, 340]]);
    return b + at(76, 150, 1.14, crail('GGSOFT', c10).b) + T(78, 336, 28, 'Three signals, one name', ten.H, c10.text);
  },
};

// ================= 11 SIDE B =================
const c11 = { bg: '#F6DFC4', text: '#23201E', main: '#23201E', a: '#23201E', r: '#D8412B', y: '#EBA92A', b: '#1F6F8B' };
const W11 = word => lay(word, { h: 92, s: 22.5, gap: 8, w: { G: 122, S: 114, O: 122, F: 104, T: 112 } });
const side = p => { const w = W11('GGSOFT'), s = 33, X = w.w + 34; return { w: X + s / 2, h: 154, b: at(0, 16, 1, solid(w, p.a)) + strip([[X, 0], [X, 154 - s / 2], [0, 154 - s / 2]], 3, s, 8.6, [p.b, p.y, p.r].reverse(), 40) }; };
export const eleven = {
  n: 11, from: '10 x 1', name: 'Side B', idea: 'Solid letters from 1. The rails from 10 run under them and turn up at the end, like on a cassette box. From ggmusic and ggtracker.',
  H: 'Northbound-Bold', T: 'Northbound-Regular', C: c11, light: '#F6DFC4', inkOn: '#23201E', dark: '#23201E', paperOn: '#F6DFC4',
  pal: [['peach', '#F6DFC4', 'background'], ['ink', '#23201E', 'text, main'], ['red', '#D8412B', 'accent'], ['yellow', '#EBA92A', 'support'], ['petrol', '#1F6F8B', 'support']],
  say: 'Ninety minutes, both sides, no skipping.', tool: 'music', game: 'Hearsay', toolSize: 62, gameSize: 60,
  logo: side, gg: p => { const w = W11('GG'); return { w: w.w, h: 92, b: solid(w, p.a) }; }, panel: { bg: '#EBA92A', text: '#23201E', C: c11 }, gamePanel: { bg: '#23201E', text: '#F6DFC4' },
  icon: s => { const W = lay('G', { h: 88, w: 116, s: 22 }); return R(0, 0, 160, 160, c11.bg) + at(22, 18, 1, solid(W, c11.a)) + ['r', 'y', 'b'].map((k, i) => s > 20 ? R(0, 120 + i * 13, 160, s > 40 ? 9 : 13, c11[k]) : i < 2 ? R(0, 122 + i * 20, 160, 20, c11[k]) : '').join(''); },
  banner: () => {
    let b = R(0, 0, 1500, 500, c11.bg); const S = (q, r) => strip(q, 3, 78, 20, [c11.r, c11.y, c11.b], r);
    b += S([[-40, 410], [820, 410], [820, 80], [1540, 80]], 90) + S([[1540, 440], [960, 440], [960, 520]], 60);
    const tape = (x, y, c, t, rot) => at(x, y, 1, R(-128, -80, 256, 160, c11.a, 12) + R(-112, -66, 224, 96, c, 6) + R(-112, -40, 224, 8, c11.r) + R(-112, -29, 224, 8, c11.y) + R(-112, -18, 224, 8, c11.b) + T(-100, -45, 17, t, eleven.H, c11.a) + R(-62, -4, 124, 32, c11.a, 16) + [-40, 40].map(q => C(q, 12, 12, c11.bg) + range(6, i => R(-1.8, -12, 3.6, 6, c11.a).replace('<rect', `<rect transform="translate(${q} 12) rotate(${i * 60})"`)).join('') + C(q, 12, 6, c11.bg)).join('') + P('M-78 80L-66 44H66L78 80Z', '#3B3734') + [-42, 42].map(q => C(q, 64, 5, c11.bg)).join(''), rot);
    b += tape(1010, 232, '#FBF3E4', 'ggtracker demo', -5) + tape(1310, 262, '#FBF3E4', 'for the car', 4);
    const w = W11('GGSOFT'); return b + at(70, 124, .88, solid(w, c11.a)) + T(72, 264, 30, 'Turn it over', eleven.H, c11.a) + T(72, 300, 22, 'Side A was the serious one.', eleven.T, c11.a);
  },
};

// ================= 12 INDEX =================
const c12 = { bg: '#17595C', text: '#F4ECD8', cream: '#F4ECD8', red: '#CF402A', ochre: '#E5AC35', ink: '#16211F', sky: '#8EC5C0' };
const TL = [['red', 'cream', 1], ['cream', 'red', 1], ['ochre', 'ink', 0], ['ink', 'cream', 0], ['sky', 'ink', 0], ['cream', 'ink', 0]];
const tiles = (word, p) => { let b = ''; [...word].forEach((l, i) => { const [bg, fg, r] = TL[i], W = lay(l, { h: 84, s: 21.5, w: { G: 84, S: 80, O: 84, F: 74, T: 82 } }), x = i * (p.mono ? 126 : 122); b += R(x, 0, 122, 122, p.mono ? p.ink : p[bg]) + at(x + (122 - W.w) / 2 + (l === 'F' ? 3 : 0), 19, 1, r ? railed(W, 3, 5.6, p.mono ? p.bg : p[fg]) : solid(W, p.mono ? p.bg : p[fg])); }); return { w: word.length * (p.mono ? 126 : 122) - (p.mono ? 4 : 0), h: 122, b }; };
export const twelve = {
  n: 12, from: '10 x 1', name: 'Index', idea: 'One color per letter from 1, as six catalog tiles. The two G tiles carry the rails from 10. Tiles can be swapped for any project. From cards, SOKOBANBAN and ggdice.',
  H: 'Touchline-Bold', T: 'Cityplanner-Regular', C: c12, light: '#F4ECD8', inkOn: '#16211F', dark: '#16211F', paperOn: '#F4ECD8',
  pal: [['teal', '#17595C', 'background'], ['cream', '#F4ECD8', 'text'], ['red', '#CF402A', 'main'], ['ochre', '#E5AC35', 'accent'], ['ink', '#16211F', 'support'], ['sky', '#8EC5C0', 'support']],
  say: 'See also: everything else we ever made.', tool: 'dice', game: 'Sokobanban', toolSize: 78, gameSize: 62, ggScale: 1.3, ggGap: 12,
  logo: p => tiles('GGSOFT', p), gg: p => tiles('GG', p), panel: { bg: '#16211F', text: '#F4ECD8', C: c12 }, gamePanel: { bg: '#E5AC35', text: '#16211F' },
  icon: s => { const W = lay('G', { s: 26 }); return R(0, 0, 160, 160, c12.red) + at(20, 20, 1.2, s > 40 ? railed(W, 3, 6.4, c12.cream) : s > 20 ? railed(W, 2, 9.6, c12.cream) : solid(W, c12.cream)) + (s > 40 ? '' : ''); },
  banner: () => {
    const q = rng(41), cs = ['cream', 'red', 'ochre', 'ink', 'sky', 'bg'], z = 125; let b = '', prev = [];
    const pic = (k, c, c2) => { const S = (pts, r = 0, cl = false) => strip(pts, 3, 40, 9, c, r, cl); return [() => S([[-9, 62.5], [62.5, 62.5], [62.5, 134]], 30), () => S([[62.5, -9], [62.5, 134]]), () => range(5, i => R(12 + i * 21, 12, 13, 101, i % 2 ? c2 : c)).join(''), () => C(62.5, 62.5, 44, c) + C(62.5, 62.5, 24, c2) + C(62.5, 62.5, 9, c), () => S([[30, 30], [30, 95], [95, 95], [95, 30]], 0, true), () => P('M0 125A125 125 0 0 1 125 0V125Z', c) + P('M42 125A83 83 0 0 1 125 42V125Z', c2) + P('M84 125A41 41 0 0 1 125 84V125Z', c), () => P('M0 125L125 0V125Z', c), () => range(4, i => R(0, 10 + i * 30, 125, 15, i % 2 ? c2 : c)).join(''), () => S([[-9, 42], [134, 42]]) + R(0, 82, 125, 22, c2)][k](); };
    for (let j = 0; j < 4; j++) for (let i = 0; i < 12; i++) { if ((j === 1 && i > 0 && i < 7)) continue; let a; do a = Math.floor(q() * 6); while (a === prev[i] || a === prev.l); prev[i] = prev.l = a; let c; do c = Math.floor(q() * 6); while (c === a || (cs[a] === 'bg' && cs[c] === 'ink') || (cs[a] === 'ink' && cs[c] === 'bg')); let d; do d = Math.floor(q() * 6); while (d === a || d === c); b += `<svg x="${i * z}" y="${j * z}" width="125.4" height="125.4" viewBox="0 0 125 125">${R(0, 0, 126, 126, c12[cs[a]])}${pic(Math.floor(q() * 9), c12[cs[c]], c12[cs[d]])}</svg>`; }
    return b + R(z - 6, z - 6, 762, 137, c12.ink) + at(z, z, 750 / 732, tiles('GGSOFT', c12).b);
  },
};

// ================= 13 LINE PLAN =================
const c13 = { bg: '#E4E8E6', text: '#1F2A33', main: '#D63C2C', k: ['#D63C2C', '#E9A81F', '#2467B0', '#2E8C57', '#B34A93', '#1E9AA8'], dot: '#FFFFFF' };
const plan = (word, p) => { const s = 17, W = lay(word, { h: 104, s, r: 20, gap: 20, w: { G: 92, S: 82, O: 92, F: 76, T: 86 } }), col = i => p.mono ? p.a : c13.k[i]; let b = '';
  W.L.forEach((q, i) => { const P2 = q.P.map(([pts, c], k) => [k && q.l === 'F' ? [pts[0], [s / 2, pts[1][1]]] : k && q.l === 'T' ? [[pts[0][0], s / 2], pts[1]] : pts, c]);
    b += at(q.x, 0, 1, K(P2.map(([pts, c]) => rail(pts, 0, c, 20)).join(''), col(i), s, 'stroke-linecap="round"') + P2.map(([pts, c], k) => (c ? [[s / 2, 52]] : k && q.l !== 'G' ? (q.l === 'F' ? [pts[0], pts[1]] : [pts[0], pts[1]]) : [pts[0], pts.at(-1)]).map(([x, y]) => C(x, y, 5, p.mono ? p.bg : p.dot)).join('')).join('')); });
  return { w: W.w + s, h: 104 + s, b: at(s / 2, s / 2, 1, b) }; };
export const thirteen = {
  n: 13, from: '10 x 1', name: 'Line Plan', idea: 'Every letter is one line in its own color from 1, turning corners like the rails from 10, with a stop at each end. From ggscapes, awalk and CARLAND.',
  H: 'StationClock-Bold', T: 'StationClock-Regular', C: c13, light: '#FFFFFF', inkOn: '#1F2A33', dark: '#1F2A33', paperOn: '#E4E8E6',
  pal: [['fog', '#E4E8E6', 'background'], ['slate', '#1F2A33', 'text'], ['red line', '#D63C2C', 'main'], ['yellow line', '#E9A81F', 'accent'], ['blue line', '#2467B0', 'support'], ['green line', '#2E8C57', 'support']],
  say: 'Change here for all games. Tools continue straight on.', tool: 'scapes', game: 'Awalk', toolSize: 60, gameSize: 62, ggScale: 1.15,
  logo: p => plan('GGSOFT', p), gg: p => plan('GG', p), panel: { bg: '#FFFFFF', text: '#1F2A33', C: c13 }, gamePanel: { bg: '#2467B0', text: '#FFFFFF' },
  icon: s => { const t = s > 40 ? 22 : 25, q = [[126, 58], [126, 34], [34, 34], [34, 126], [126, 126], [126, 88], [84, 88]]; return R(0, 0, 160, 160, '#FFFFFF') + K(rail(q, 0, false, 18), c13.k[0], t, 'stroke-linecap="round"') + (s > 20 ? [q[0], q.at(-1)].map(([x, y]) => C(x, y, s > 40 ? 6 : 7, '#fff')).join('') : ''); },
  banner: () => {
    let b = R(0, 0, 1500, 500, c13.bg); const k = c13.k, ln = (q, c, r = 30) => K(rail(q, 0, false, r), c, 14), stop = (x, y, t, dx = 0, dy = -18, a = 'middle') => C(x, y, 9.5, '#fff', `stroke="${c13.text}" stroke-width="3.6"`) + T(x + dx, y + dy, 19, t, thirteen.H, c13.text, `text-anchor="${a}"`);
    b += P('M-10 330H620L700 410H1510V446H685L605 366H-10Z', '#C5DCE4');
    b += ln([[-20, 440], [560, 440], [780, 440], [780, 80], [1520, 80]], k[0]) + ln([[-20, 480], [860, 480], [860, 190], [1520, 190]], k[1]) + ln([[-20, 54], [930, 54], [930, 300], [1520, 300]], k[2]) + ln([[1010, 520], [1010, 40], [1010, -20]], k[3]) + ln([[1250, -20], [1250, 390], [1520, 390]], k[4]) + ln([[1110, 520], [1110, 245], [1400, 245], [1400, -20]], k[5]);
    b += stop(1010, 80, 'ggpaint', 14, -16, 'start') + stop(1250, 80, 'ggcanvas', -14, -16, 'end') + stop(1400, 80, 'ggsculpt', -14, -16, 'end') + stop(1010, 190, 'ggtracker', 14, -16, 'start') + stop(1250, 190, 'ggdice', -14, -16, 'end') + stop(930, 245, 'murk', 14, 6, 'start') + stop(1110, 300, 'Hangtown', 14, 28, 'start') + stop(1250, 300, 'CARLAND', 14, 28, 'start') + stop(1010, 382, 'Skiibal', -18, 6, 'end') + stop(1420, 390, 'duel', 0, 32) + stop(1110, 470, 'CURIO', 18, 6, 'start') + stop(120, 440, 'ggtext', 0, -16) + stop(300, 440, 'ggdesk', 0, -16) + stop(480, 440, 'ggscapes', 0, -16);
    return b + at(66, 122, 1.06, plan('GGSOFT', c13).b) + T(76, 304, 24, 'Tools and games, all lines running', thirteen.H, c13.text);
  },
};

// ================= 14 LOOM =================
const c14 = { bg: '#2E1A30', text: '#F2E8D5', w: '#F2E8D5', main: '#F2B632', k: ['#F2B632', '#E4533A', '#3EAFB0', '#D65C9B', '#7FB04A', '#F2B632'], a: '#F2E8D5' };
const loom = (word, p) => { const s = 28, W = lay(word, { h: 108, s, gap: 11, w: { G: 104, S: 96, O: 104, F: 88, T: 100 } }); let v = '', h = '';
  W.L.forEach((q, i) => q.P.forEach(([pts, c]) => { const m = pts.length; for (let k = 0; k < (c ? m : m - 1); k++) { const A = pts[k], B = pts[(k + 1) % m], up = A[0] === B[0], e0 = c || k > 0 ? 1 : 0, e1 = c || k < m - 2 ? 1 : 0, g = Math.sign(up ? B[1] - A[1] : B[0] - A[0]), y = up ? 1 : -1;
    let a = (up ? A[1] : A[0]) - g * e0 * y * s / 2, z = (up ? B[1] : B[0]) + g * e1 * y * s / 2; const lo = Math.min(a, z), hi = Math.max(a, z);
    if (up) v += R(q.x + A[0] - s / 2, lo, s, hi - lo, p.mono ? p.a : c14.k[i]); else h += offs(3, s, 6.4).map(o => R(q.x + lo - (e0 || e1 ? 0 : 0), A[1] + o - 3.2, hi - lo, 6.4, p.w)).join(''); } }));
  return { w: W.w, h: 108, b: v + h }; };
export const fourteen = {
  n: 14, from: '10 x 1', name: 'Loom', idea: 'Uprights are the solid color bars from 1, crossbars are the three rails from 10. Together they weave the name. From ggtexture, CURIO and ggcanvas.',
  H: 'Ionframe-Bold', T: 'CornerOffice-Regular', caps: true, C: c14, light: '#F2E8D5', inkOn: '#2E1A30', dark: '#2E1A30', paperOn: '#F2E8D5',
  pal: [['plum', '#2E1A30', 'background'], ['weft', '#F2E8D5', 'text'], ['yellow', '#F2B632', 'main'], ['red', '#E4533A', 'accent'], ['cyan', '#3EAFB0', 'support'], ['pink', '#D65C9B', 'support']],
  say: 'Over, under, over, under, save, over, under.', tool: 'texture', game: 'CURIO', toolSize: 48, gameSize: 60, ggScale: 1.15,
  logo: p => loom('GGSOFT', p), gg: p => loom('GG', p), panel: { bg: '#4A2C4D', text: '#F2E8D5', C: c14 },
  icon: s => { const q = (x, y, w, h) => (s > 40 ? offs(3, h, 7) : s > 20 ? offs(2, h, 11) : [0]).map(o => { const t = s > 40 ? 7 : s > 20 ? 11 : h; return R(x, y + h / 2 + o - t / 2, w, t, c14.w); }).join(''); return R(0, 0, 160, 160, c14.bg) + R(22, 20, 32, 120, c14.k[0]) + R(106, 20, 32, 38, c14.k[0]) + R(106, 72, 32, 68, c14.k[0]) + q(54, 20, 52, 30) + q(54, 110, 52, 30) + q(76, 72, 30, 28); },
  banner: () => {
    let b = R(0, 0, 1500, 500, c14.bg); const X = i => 905 + i * 75, Y = j => 22 + j * 68;
    range(9, i => { b += R(X(i), 0, 46, 500, c14.k[i % 5]); }); range(7, j => { range(9, i => { if ((i + j) % 2) return; b += offs(3, 46, 10.5).map(o => R(X(i) - 15, Y(j) + 23 + o - 5.25, 76.5, 10.5, c14.w)).join(''); }); });
    // where the weft goes over, the warp must not show between the rails
    let over = ''; range(7, j => range(9, i => { if ((i + j) % 2) { over += offs(3, 46, 10.5).map(o => R(X(i) - 15, Y(j) + 23 + o - 5.25, 14.5, 10.5, c14.w) + R(X(i) + 46.5, Y(j) + 23 + o - 5.25, 14.5, 10.5, c14.w)).join(''); } })); b += over;
    b += range(3, i => R(0, 408 + i * 17.7, 890, 10.5, c14.w)).join('') + R(70, 380, 46, 120, c14.k[1]) + R(145, 440, 46, 60, c14.k[2]) + R(145, 380, 46, 28, c14.k[2]);
    return b + at(70, 116, 1.2, loom('GGSOFT', c14).b) + T(72, 312, 27, 'WOVEN IN ONE PIECE', fourteen.H, c14.text);
  },
};

// ================= 15 HIGH RISE =================
const c15 = { bg: '#B02E1E', text: '#FBF0DA', main: '#FBF0DA', a: '#FBF0DA', deep: '#7E1D13', ink: '#241311', ochre: '#EDB23F' };
const rise = (word, p, h = 200) => { const W = lay(word, { h, s: 36, gap: 9, w: { G: 106, S: 100, O: 104, F: 90, T: 104 } }); return { w: W.w, h, b: railed(W, 3, 8.6, p.a) }; };
export const fifteen = {
  n: 15, from: '10 x 1', name: 'High Rise', idea: 'The tall narrow letters from 1, built entirely out of the rails from 10, in one color. A theater poster you can read from across the street. From hangtown and grap.',
  H: 'Beanpole-Bold', T: 'Touchline-Regular', C: c15, light: '#FBF0DA', inkOn: '#B02E1E', dark: '#241311', paperOn: '#FBF0DA',
  pal: [['poster', '#B02E1E', 'background'], ['cream', '#FBF0DA', 'text, main'], ['shade', '#7E1D13', 'support'], ['night', '#241311', 'support'], ['window', '#EDB23F', 'accent']],
  say: 'Take the stairs. The elevator is a physics simulation.', tool: 'desk', game: 'Hangtown', toolSize: 80, gameSize: 72, ggScale: 1.25, ggGap: 10,
  logo: p => rise('GGSOFT', p), gg: p => rise('GG', p, 170), panel: { bg: '#241311', text: '#FBF0DA', C: { ...c15, a: '#EDB23F' } }, gamePanel: { bg: '#FBF0DA', text: '#241311' },
  icon: s => { const W = lay('G', { h: 132, w: 96, s: 32 }); return R(0, 0, 160, 160, c15.bg) + at(32, 14, 1, s > 40 ? railed(W, 3, 7.8, c15.a) : s > 20 ? railed(W, 2, 12, c15.a) : solid(W, c15.a)); },
  banner: () => {
    let b = R(0, 0, 1500, 500, c15.bg); const tw = (x, w, h, c) => strip([[x, 540], [x, 500 - h], [x + w, 500 - h], [x + w, 540]], 3, 40, 9.5, c), r = rng(6);
    b += tw(820, 90, 200, c15.deep) + tw(1000, 110, 330, c15.deep) + tw(1210, 90, 250, c15.deep) + tw(1400, 90, 390, c15.deep);
    b += R(872, 372, 86, 140, c15.bg) + R(1078, 232, 128, 300, c15.bg) + tw(895, 100, 150, c15.a) + tw(1100, 100, 270, c15.a) + tw(1300, 110, 190, c15.a);
    for (const [x, y, n, m] of [[929, 398, 2, 4], [1134, 278, 2, 8], [1336, 358, 2, 5]]) range(m, j => range(n, i => { if (r() < .72) b += R(x + i * 20, y + j * 27, 12, 16, c15.ochre); }));
    return b + at(64, 96, 1.12, rise('GGSOFT', c15).b) + T(66, 374, 38, 'Two people. Many floors.', fifteen.H, c15.a) + T(66, 412, 25, 'Games and tools, open all night', fifteen.T, c15.a);
  },
};

// ================= 16 ECHO =================
const c16 = { bg: '#2A3390', text: '#F6EEDC', a: '#F6EEDC', main: '#F6EEDC', y: '#F5C02F', r: '#EE4E3A', c: '#4CC1C9' };
// The echoes of G, S and O are plain blocks, so nothing shows through the holes of the letter in front.
const trail = (W, p, st = 9, t = 2.4) => { const box = i => 'GSO'.includes(W.L[i].l), own = i => !box(i), all = b => W.L.map((q, i) => box(i) ? b(q) : '').join('');
  const q = (d, c) => at(d, d, 1, K(path(W, 0, own), p.bg, W.s + t * 2, 'stroke-miterlimit="8" stroke-linecap="square"') + all(q => R(q.x - t, -t, q.w + t * 2, W.h + t * 2, p.bg) + (d ? R(q.x, 0, q.w, W.h, c) : '')) + solid(W, c, d ? own : undefined)); return q(st * 3, p.c) + q(st * 2, p.r) + q(st, p.y) + q(0, p.a); };
const echo = (word, p) => { const W = lay(word, { s: 24, gap: 34, w: { G: 96, S: 88, O: 94, F: 82, T: 90 } }); return { w: W.w + 27, h: 127, b: trail(W, p) }; };
export const sixteen = {
  n: 16, from: '10 x 1', name: 'Echo', idea: 'Solid letters from 1 that leave three rails behind them, like the station logo flying in before the late film. From SHINY, skiibal and divers.',
  H: 'Plainspoken-Bold', T: 'Plainspoken-Regular', C: c16, light: '#F6EEDC', inkOn: '#2A3390', dark: '#151A4D', paperOn: '#F6EEDC',
  pal: [['ultramarine', '#2A3390', 'background'], ['bone', '#F6EEDC', 'text, main'], ['yellow', '#F5C02F', 'accent'], ['red', '#EE4E3A', 'support'], ['cyan', '#4CC1C9', 'support']],
  say: 'And now, our feature presentation presentation presentation.', tool: 'canvas', game: 'Skiibal', toolSize: 60, gameSize: 62, ggScale: 1.45, ggDrop: -13,
  logo: p => echo('GGSOFT', p), gg: p => echo('GG', p), panel: { bg: '#151A4D', text: '#F6EEDC', C: { ...c16, bg: '#151A4D' } }, gamePanel: { bg: '#F5C02F', text: '#151A4D' },
  icon: s => R(0, 0, 160, 160, c16.bg) + (s > 20 ? at(16, 16, 1, trail(lay('G', { h: 98, w: 98, s: s > 40 ? 25 : 27 }), c16, s > 40 ? 10 : 11, s > 40 ? 2.6 : 0)) : at(14, 14, 1, (W => at(18, 18, 1, solid(W, c16.r)) + solid(W, c16.a))(lay('G', { h: 114, w: 114, s: 31 })))),
  banner: () => {
    let b = R(0, 0, 1500, 500, c16.bg); const cs = [c16.c, c16.r, c16.y, c16.a], tr = (fn, st) => cs.map((c, i) => { const d = (3 - i) * st; return at(d, d, 1, fn(c)); }).join(''), o = `stroke="${c16.bg}" stroke-width="7" stroke-linejoin="miter"`;
    b += tr(c => C(1030, 130, 92, c, o), 24) + tr(c => R(1220, 210, 150, 150, c, 0, o), 24) + tr(c => P('M960 440L1050 290L1140 440Z', c, o), 20) + tr(c => P('M1330 40H1440V84H1330Z', c, o), 20);
    const L = echo('GGSOFT', c16); return b + at(66, 140, 1.04, L.b) + T(68, 332, 30, 'Coming up after this', sixteen.H, c16.a);
  },
};
