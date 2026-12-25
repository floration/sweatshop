// Concepts 13 to 16: Staring Contest, Contour, Night Drive, Chisel
import { f, R, C, E, P, K, T, at, fit, poly, box, ringD, arc, bez, line, vstroke, sLine, clip, grad, radial, shadow, segs, dist, grid, contour, rng, noise, range, mix } from '../lib.mjs';

// ================= 13 STARING CONTEST =================
const c13 = { bg: '#F79DBB', text: '#33113D', main: '#33113D', lime: '#B9E34A', red: '#E2314D', white: '#FFF7EC', a: '#33113D', hole: '#FFF7EC' };
const rj = 'stroke-linecap="round" stroke-linejoin="round"';
const eyeG = (p, look, iris = 1) => C(50, 50, 32, p.hole) + (p.mono ? C(50 + look * 9, 41, 12, p.a) : C(50 + look * 9, 41, 14.5, p.lime) + C(50 + look * 11, 41, 9, p.a) + C(50 + look * 11 - 4, 36, 3.4, p.white)) + K(line(arc(50, 50, 36.5, 36.5, -40, -352, 60)), p.a, 27, rj) + K('M88 58H60M88 58V84', p.a, 20, rj);
const mouth = p => C(48, 50, 48, p.a) + (p.mono ? P('M20 40H76Q80 78 48 80Q16 78 20 40Z', p.hole) + P('M28 40l7 13l7 -13l7 13l7 -13l7 13l7 -13Z', p.a) : clip('M18 38H78Q83 82 48 83Q13 82 18 38Z', R(0, 0, 100, 100, '#8E1838') + E(50, 82, 24, 18, p.red) + P('M16 36h16v12q-8 7 -16 0ZM33 36h15v15q-7 6 -15 0ZM49 36h15v15q-7 6 -15 0ZM65 36h16v12q-8 7 -16 0Z', p.white)));
const blobS = p => K(line(sLine(27, 26, 55)), p.a, 27, rj);
const stare = (word, p) => { let x = 0, b = '', n = 0; for (const l of word) { const [w, d] = l === 'G' ? [101, eyeG(p, n++ ? -1 : 1)] : l === 'S' ? [80, blobS(p)] : l === 'O' ? [96, mouth(p)] : l === 'F' ? [74, K('M59 14.5H14.5V85.5M14.5 53H50', p.a, 29, rj)] : [82, K('M14.5 14.5H67.5M41 14.5V85.5', p.a, 29, rj)]; b += at(x, 0, 1, d); x += w + 5; } return { w: x - 5, h: 100, b }; };
export const thirteen = {
  n: 13, name: 'Staring Contest', idea: 'The two Gs are looking at each other and neither will blink. The O has opinions. From AREA 69, pevil and jjquint.',
  H: 'Marshmallow-Bold', T: 'WarmMilk-Regular', C: c13, light: '#FFF7EC', inkOn: '#33113D', dark: '#33113D', paperOn: '#FFF7EC',
  pal: [['gum', '#F79DBB', 'background'], ['plum', '#33113D', 'text, main'], ['bile', '#B9E34A', 'accent'], ['tongue', '#E2314D', 'support'], ['tooth', '#FFF7EC', 'support']],
  say: 'Sixty singles near you. Some of them have hands.', tool: 'paint', game: 'AREA 69', toolSize: 56, gameSize: 56, abc: 20,
  logo: p => stare('GGSOFT', p), gg: p => stare('GG', p), panel: { bg: '#B9E34A', text: '#33113D', C: c13 },
  icon: s => R(0, 0, 160, 160, c13.bg) + at(20, 20, 1.2, s > 40 ? eyeG(c13, 1) : C(50, 50, 32, c13.white) + C(50, 42, 10, c13.a) + K(line(arc(50, 50, 38, 38, -48, -352, 60)), c13.a, 21, rj) + K('M90 60H66M90 60V88', c13.a, 17, rj)),
  banner: () => {
    const r = rng(77), LX = 750, LY = 170, cols = ['#B9E34A', '#E2314D', '#FFF7EC', '#7A3B8F', '#F2689A', '#4FB8A8', '#FFC24A']; let b = R(0, 0, 1500, 500, c13.bg) + C(750, 190, 520, '#F9B0C9') + C(750, 190, 400, '#FBC3D6');
    const eye = (x, y, s, sx, sy) => { const a = Math.atan2(LY - sy, LX - sx), d = s * .36; return C(x, y, s, '#FFF7EC') + C(x + d * Math.cos(a), y + d * Math.sin(a), s * .52, c13.a) + C(x + d * Math.cos(a) - s * .16, y + d * Math.sin(a) - s * .18, s * .15, '#fff'); };
    const mon = (x, y, s, c, k) => { const w = s * (.8 + r() * .35), h = s * (1.1 + r() * .9), e = x + 0; let o = '';
      const dk = mix(c, '#33113D', .22);
      if (k % 5 === 0) o += P(`M${x - w * .62} ${y - h * .75}L${x - w * .78} ${y - h * 1.22}L${x - w * .2} ${y - h * .95}ZM${x + w * .62} ${y - h * .75}L${x + w * .78} ${y - h * 1.22}L${x + w * .2} ${y - h * .95}Z`, dk); // horns
      if (k % 5 === 1) o += range(3, i => K(`M${x + (i - 1) * w * .4} ${y - h * .9}Q${x + (i - 1) * w * .5} ${y - h * 1.2} ${x + (i - 1) * w * .8} ${y - h * 1.25 - (i % 2) * 14}`, c, s * .1, rj)).join('');
      if (k % 5 === 3) o += P(poly(range(18, i => { const a = Math.PI + i * Math.PI / 17, q = i % 2 ? 1.0 : 1.22; return [x + w * q * Math.cos(a), y - h * .45 + h * .55 * q * Math.sin(a)]; })), dk);
      o += P(k % 5 === 2 ? `M${x - w} ${y + 60}V${y - h * .7}Q${x - w} ${y - h} ${x - w * .7} ${y - h}H${x + w * .7}Q${x + w} ${y - h} ${x + w} ${y - h * .7}V${y + 60}Z` : `M${x - w} ${y + 60}V${y - h * .42}A${w} ${h * .58} 0 0 1 ${x + w} ${y - h * .42}V${y + 60}Z`, c);
      if (k % 5 === 1) o += range(3, i => { const X = x + (i - 1) * w * .8, Y = y - h * 1.25 - (i % 2) * 14; return eye(X, Y, s * .19, X, Y); }).join('');
      const ey = y - h * .55, n = [2, 0, 3, 1, 2, 1, 5][k % 7] || (k % 5 === 1 ? 0 : 1); if (n === 1) o += eye(x, ey, s * .38, x, ey); else if (n === 5) o += range(5, i => eye(x + (i - 2) * w * .34, ey + (i % 2) * s * .26, s * .15, x, ey)).join(''); else o += range(n, i => eye(x + (i - (n - 1) / 2) * w * (1.25 / n), ey + (n === 3 && i === 1 ? -s * .18 : 0), s * (n === 3 ? .2 : .27), x, ey)).join('');
      const my = y - h * .55 + s * .52, q = k % 4; o += q === 0 ? K(`M${x - w * .3} ${my}Q${x} ${my + s * .14} ${x + w * .3} ${my}`, c13.a, s * .06, rj) + P(`M${x - w * .1} ${my + 2}h${s * .13}l${-s * .065} ${s * .16}Z`, '#fff') : q === 1 ? E(x, my + s * .05, s * .13, s * .17, c13.a) : q === 2 ? K(`M${x - w * .32} ${my}l${w * .16} ${s * .1}l${w * .16} ${-s * .1}l${w * .16} ${s * .1}l${w * .16} ${-s * .1}`, c13.a, s * .055, rj) : P(`M${x - w * .4} ${my - 4}H${x + w * .4}Q${x + w * .34} ${my + s * .3} ${x} ${my + s * .3}T${x - w * .4} ${my - 4}Z`, c13.a) + range(4, i => R(x - w * .32 + i * w * .17, my - 4, w * .13, s * .1, '#fff', 2)).join('');
      return o; };
    let k = 0, last = -1; const pick = () => { let i; do i = Math.floor(r() * cols.length); while (i === last); last = i; return cols[i]; };
    for (let i = 0; i < 15; i++) b += mon(20 + i * 104, 392 - 95 * Math.abs((i - 7) / 7) ** 1.6, 46 + r() * 12, mix(pick(), c13.bg, .3), k++);
    for (let i = 0; i < 12; i++) b += mon(-10 + i * 138, 470 - 60 * Math.abs((i - 5.5) / 5.5) ** 2, 62 + r() * 14, pick(), k++);
    for (let i = 0; i < 9; i++) b += mon(40 + i * 180, 560, 76 + r() * 12, pick(), k++);
    const L = stare('GGSOFT', c13); return b + at(750 - 330, 60, 660 / L.w, L.b);
  },
};

// ================= 14 CONTOUR =================
const c14 = { bg: '#E6EBD3', text: '#1F3D30', main: '#1F3D30', line: '#A5662F', water: '#5E9DBB', wood: '#B8CFA0', accent: '#C4402B', a: '#1F3D30', hole: '#E6EBD3' };
const T14 = { G: [98, x => [arc(x + 48, 50, 36, 37, -40, -355, 44), [[x + 84, 54], [x + 58, 54]]]], S: [80, x => [bez([[x + 66, 27], [x + 56, 8], [x + 14, 8], [x + 14, 31], [x + 14, 56], [x + 67, 44], [x + 67, 70], [x + 67, 94], [x + 20, 92], [x + 12, 73]], 16)]], O: [98, x => [arc(x + 48, 50, 36, 37, 0, 360, 48)]], F: [76, x => [[[x + 66, 13], [x + 14, 13], [x + 14, 87]], [[x + 14, 50], [x + 56, 50]]]], T: [80, x => [[[x + 6, 13], [x + 74, 13]], [[x + 40, 13], [x + 40, 87]]]] };
const map14 = word => { let x = 0, l = []; for (const c of word) { l.push(...T14[c][1](x)); x += T14[c][0] + 7; } return { w: x - 7, S: segs(l) }; };
const mem = {}; const hill = word => mem[word] ||= (() => { const m = map14(word), W = m.w; const G = grid((x, y) => { const d = dist(m.S, x, y) - 13; return d > 0 ? d + (noise(x / 26 + 5, y / 26) - .5) * Math.min(d, 26) * .9 : d; }, -46, -46, W + 46, 146, 1.5); return { W, G, d: contour(G, 0) }; })();
const contours = (word, p) => { const h = hill(word), out = p.mono ? [5, 11] : [4.5, 9.5, 15.5, 22.5, 31], M = p.mono ? 22 : 46; let b = ''; out.slice().reverse().forEach((o, i) => { b += p.mono ? '' : P(contour(h.G, o), mix(c14.bg, '#C9D9A9', (i + 1) / 5.5)); }); out.forEach((o, i) => { b += K(contour(h.G, o), p.mono ? p.a : p.line, [2.6, 2.1, 1.7, 1.4, 1.1][i]); });
  b += P(h.d, p.a) + K(contour(h.G, -5.2), p.hole, 1.5) + K(contour(h.G, -9.4), p.hole, 1.3); return { w: h.W + M * 2, h: 100 + M * 2, b: at(M, M, 1, b) }; };
export const fourteen = {
  n: 14, name: 'Contour', idea: 'Our name as a mountain range, surveyed and printed on folding paper. From ggscapes, CARLAND, SKIIBAL and divers.',
  H: 'Farmstead-Bold', T: 'OpenWindow-Regular', C: c14, light: '#E6EBD3', inkOn: '#1F3D30', dark: '#1F3D30', paperOn: '#E6EBD3',
  pal: [['meadow', '#E6EBD3', 'background'], ['forest', '#1F3D30', 'text, main'], ['height', '#A5662F', 'support'], ['wood', '#B8CFA0', 'support'], ['lake', '#5E9DBB', 'support'], ['trail', '#C4402B', 'accent']],
  say: 'Turn left at the volcano. Do not feed the skiers.', tool: 'scapes', game: 'CARLAND', toolSize: 60, gameSize: 56, abc: 21,
  logo: p => contours('GGSOFT', p), gg: p => { const h = hill('GG'); return { w: h.W, h: 100, b: P(h.d, p.a) + K(contour(h.G, -6), p.hole, 2.4) }; }, panel: { bg: '#B8CFA0', text: '#1F3D30', C: { ...c14, hole: '#B8CFA0' } }, gamePanel: { bg: '#C4402B', text: '#FFFFFF' },
  icon: s => { const h = hill('G'); return R(0, 0, 160, 160, s > 40 ? '#B8CFA0' : c14.bg) + (s > 40 ? [36, 28, 20.5, 13, 6].map((o, i) => P(contour(h.G, o), mix('#B8CFA0', '#EEF1DC', (i + 1) / 5), `stroke="${c14.line}" stroke-width="2.2" transform="translate(33 30)"`)).join('') + at(33, 30, 1, P(h.d, c14.a) + K(contour(h.G, -6), c14.hole, 2)) : at(12, 12, 1.4, P(h.d, c14.a))); },
  banner: () => {
    const m = map14('GGSOFT'), s = 1.44, ox = 330, oy = 170, W = 1500, inv = (x, y) => dist(m.S, (x - ox) / s, (y - oy) / s) * s - 13 * s;
    const fbm = (x, y) => noise(x / 210 + 3, y / 210 + 7) * .62 + noise(x / 90 + 9, y / 90) * .27 + noise(x / 38, y / 38 + 4) * .11;
    const height = (x, y) => { const d = Math.max(0, inv(x, y)); return -((fbm(x, y) * 1.0 - .05) + .75 * Math.exp(-d / 62) - .9 * Math.exp(-(((x - 1240) / 170) ** 2 + ((y - 400) / 95) ** 2)) + .55 * Math.exp(-(((x - 170) / 120) ** 2 + ((y - 110) / 90) ** 2)) + .5 * Math.exp(-(((x - 1330) / 120) ** 2 + ((y - 90) / 80) ** 2))); };
    const G = grid(height, -20, -20, 1520, 520, 5); let b = R(0, 0, W, 500, '#DCE5C4');
    const tint = ['#CFDDB2', '#DDE5C2', '#E9EACB', '#F1ECCF', '#F4E8C6', '#F2E0B7', '#EFD8A8', '#EACD98']; b += P(contour(G, .1), '#CFDDB2');
    range(8, i => { b += P(contour(G, -(.16 + i * .14)), tint[i]); }); range(34, i => { b += K(contour(G, -(.18 + i * .035)), c14.line, i % 5 ? .9 : 2, 'opacity=".85"'); });
    const lake = contour(G, 9) , low = grid((x, y) => -height(x, y) - .1, -20, -20, 1520, 520, 5), wd = contour(low, 0); b += P(wd, '#A9CFDF') + clip(wd, range(60, i => K(`M0 ${i * 9}H1500`, c14.water, 1, 'opacity=".5"')).join('')) + K(wd, c14.water, 3);
    b += range(16, i => R(i * 100 - 1, 0, 1.2, 500, '#4E7C94', 0, 'opacity=".45"')).join('') + range(5, i => R(0, i * 100 + 49, 1500, 1.2, '#4E7C94', 0, 'opacity=".45"')).join('');
    const tr = 'M-10 420C80 440 120 350 210 362S320 440 420 420S600 360 760 402S980 440 1060 380S1120 250 1210 240S1380 260 1510 190'; b += K(tr, '#FFFFFF', 8) + K(tr, c14.accent, 4.5, 'stroke-dasharray="16 9"');
    const L = hill('GGSOFT'); b += at(ox, oy, s, K(L.d, '#F4EFD6', 5) + P(L.d, c14.a) + K(contour(L.G, -5.2), c14.hole, 1.3) + K(contour(L.G, -9.4), c14.hole, 1.1));
    const lab = (x, y, t, n, c = c14.a, dx = 16) => (n ? P(`M${x - 8} ${y + 7}L${x} ${y - 8}L${x + 8} ${y + 7}Z`, c) : '') + `<g stroke="#F1ECCF" stroke-width="5" stroke-linejoin="round" paint-order="stroke">${T(x + dx, y + 1, 21, t, 'Farmstead-Bold', c)}${n ? T(x + dx, y + 21, 17, n, 'OpenWindow-Regular', c) : ''}</g>`;
    b += lab(130, 108, 'Murk', '1,204 m, foggy') + lab(1300, 84, 'Skiibal', '2,310 m, no survivors') + lab(1170, 410, 'Lake Globular', '', '#2A5F7A', 0) + lab(66, 300, 'Hangtown', '-480 m, upside down') + lab(470, 88, 'Carland', 'next exit') + lab(900, 100, 'Heartwood', '3,007 trees') + lab(560, 466, 'You are here', '', c14.accent, 18) + C(560, 460, 9, c14.accent) + C(560, 460, 4, '#fff');
    b += at(1420, 330, 1, P('M0 -44L12 0L0 -10L-12 0Z', c14.a) + P('M0 44L12 0L0 10L-12 0Z', '#fff', `stroke="${c14.a}" stroke-width="2"`) + T(0, -50, 22, 'N', 'Farmstead-Bold', c14.a, 'text-anchor="middle"'));
    return b + R(24, 450, 200, 9, c14.a) + R(74, 452, 50, 5, '#fff') + R(174, 452, 50, 5, '#fff') + [[24, '0'], [120, '1'], [218, '2 evenings']].map(([x, t]) => T(x, 482, 17, t, 'OpenWindow-Regular', c14.a)).join('');
  },
};

// ================= 15 NIGHT DRIVE =================
const c15 = { bg: '#4A0D1E', text: '#F8E7C6', main: '#E6B450', black: '#14070C', crimson: '#8C1C33', haze: '#C4473F', a: '#E6B450', thin: '#F8E7C6' };
const H15 = 150, th = 3.4;
const side15 = (x, w, top, bot) => { const r = w / 2; return `M${x + r} ${top}A${r} ${r} 0 0 0 ${x} ${top + r}V${bot - r}A${r} ${r} 0 0 0 ${x + r} ${bot}V${bot - 8}A${r - 17} ${r - 8} 0 0 1 ${x + 17} ${bot - r}V${top + r}A${r - 17} ${r - 8} 0 0 1 ${x + r} ${top + 8}Z`; };
const hair = (d, p) => K(d, p.thin, th);
const DEC = {
  G: { w: 72, b: p => P(side15(0, 72, 0, H15), p.a) + hair(`M36 1.7A34.3 34.3 0 0 1 70.3 36V50M36 10A26 26 0 0 1 62 36V50`, p) + hair(`M36 148.3A34.3 34.3 0 0 0 70.3 114V86H34M36 140A26 26 0 0 0 62 114V94H34`, p) },
  O: { w: 72, b: p => P(side15(0, 72, 0, H15), p.a) + hair(`M36 1.7A34.3 34.3 0 0 1 70.3 36V114A34.3 34.3 0 0 1 36 148.3M36 10A26 26 0 0 1 62 36V114A26 26 0 0 1 36 140`, p) },
  S: { w: 64, b: p => P(vstroke(bez([[59, 40], [59, 12], [46, 1.7], [32, 1.7], [15, 1.7], [9, 16], [9, 34], [9, 76], [55, 72], [55, 114], [55, 134], [47, 148.3], [32, 148.3], [16, 148.3], [5, 138], [5, 108]], 26), t => 3.4 + 15 * Math.sin(Math.PI * Math.min(1, Math.max(0, (t - .2) / .6))) ** 1.3), p.a) + hair('M51 40V34C51 18 44 10 33 10M13 108V116C13 132 20 140 31 140', p) },
  F: { w: 58, b: p => R(0, 0, 17, H15, p.a) + hair('M17 1.7H58M17 10H58M17 86H48M17 94H48', p) },
  T: { w: 70, b: p => R(26.5, 0, 17, H15, p.a) + hair('M0 1.7H70M0 10H70', p) },
};
const deco = (word, p) => { let x = 0, b = ''; for (const l of word) { b += at(x, 0, 1, DEC[l].b(p)); x += DEC[l].w + 17; } return { w: x - 17, h: H15, b }; };
export const fifteen = {
  n: 15, name: 'Night Drive', idea: 'Slow jazz, crimson haze and one lane left open. Half of each letter is brass, the other half only light. From CARLAND and murk.',
  H: 'Penthouse-Bold', T: 'SundayPaper-Regular', caps: true, C: c15, light: '#F8E7C6', inkOn: '#4A0D1E', dark: '#14070C', paperOn: '#E6B450',
  pal: [['wine', '#4A0D1E', 'background'], ['lamplight', '#F8E7C6', 'text'], ['brass', '#E6B450', 'main'], ['crimson', '#8C1C33', 'support'], ['haze', '#C4473F', 'accent'], ['asphalt', '#14070C', 'support']],
  say: 'The radio only gets one station after midnight.', tool: 'music', ggScale: 1.18, game: 'CARLAND', toolSize: 68, gameSize: 62,
  logo: p => deco('GGSOFT', p), gg: p => deco('GG', p), panel: { bg: '#14070C', text: '#F8E7C6', C: c15 }, gamePanel: { bg: '#E6B450', text: '#14070C' },
  icon: s => R(0, 0, 160, 160, c15.bg) + (s > 40 ? range(4, i => K(`M${14 + i * 9} 160V${80}A${66 - i * 9} ${66 - i * 9} 0 0 1 ${146 - i * 9} 80V160`, c15.main, i ? 1.6 : 4)).join('') + at(53, 37, .75, DEC.G.b(c15)) + R(0, 152, 160, 8, c15.main) : at(38, 8, 1, P(`M46 0A46 46 0 0 0 0 46V98A46 46 0 0 0 46 144V128A20 30 0 0 1 26 98V46A20 30 0 0 1 46 16Z`, c15.main) + K('M46 6A34 40 0 0 1 82 46V52M46 138A34 40 0 0 0 82 98V84H46', c15.thin, s > 20 ? 11 : 14))),
  banner: () => {
    const r = rng(19), sky = grad([[0, '#1E0711'], [.55, '#7A1830'], [.86, '#CF5641'], [1, '#EFA05A']]), beam = grad([[0, '#FFF0C8', .75], [1, '#FFE6A8', 0]], 1, 0), sh = radial([[0, '#FFE9B8', .8], [1, '#FFE9B8', 0]]); let b = sky.d + beam.d + sh.d + R(0, 0, 1500, 420, sky.u);
    b += range(40, i => C(r() * 1500, r() * 170, .8 + r() * 1.3, c15.text, 'opacity=".7"')).join('') + C(1290, 110, 130, sh.u, 'opacity=".5"') + C(1290, 110, 56, '#F8DFA6');
    const tower = (x, w, h, c, win) => { const y = 412 - h; let o = R(x, y + h * .34, w, h, c) + R(x + w * .12, y + h * .16, w * .76, h, c) + R(x + w * .26, y + h * .05, w * .48, h, c) + R(x + w * .44, y - h * .02, w * .12, h * .1, c) + R(x + w / 2 - 1.5, y - h * .16, 3, h * .2, c);
      if (win) for (let X = x + 8; X < x + w - 10; X += 13) for (let Y = y + h * .36; Y < 400; Y += 17) if (r() < .42) o += R(X, Y, 5.5, 9.5, r() < .8 ? '#F2B24E' : '#FBE3A8'); if (win) o += range(3, i => R(x + w * (.36 + i * .12), y + h * .08, w * .04, h * .22, '#F2B24E', 0, 'opacity=".75"')).join(''); return o; };
    for (let i = 0; i < 22; i++) b += tower(-30 + i * 72, 62 + r() * 22, (Math.abs(i - 10.5) < 6 ? 66 : 100) + r() * 150 * (Math.abs(i - 10.5) < 6 ? .2 : .2 + Math.abs(i - 10.5) / 14), '#8E2338', 0);
    for (let i = 0; i < 15; i++) { const x = -40 + i * 108; b += tower(x, 78 + r() * 30, (Math.abs(x - 690) < 420 ? 44 : 190) + r() * (Math.abs(x - 690) < 420 ? 48 : 86), '#3A0A1A', 1); }
    b += R(0, 408, 1500, 92, '#14070C') + R(0, 408, 1500, 3, '#E6B450') + range(13, i => R(-20 + i * 125, 455, 62, 5, '#E6B450')).join('');
    const palm = (x, h, k) => { let o = K(`M${x} 412Q${x + 10 * k} ${412 - h / 2} ${x + 24 * k} ${412 - h}`, '#14070C', 8); return o + range(8, i => { const a = -.25 + i * -.38, X = x + 24 * k, Y = 412 - h, l = 72; const ex = X + l * Math.cos(a), ey = Y + l * .55 * Math.sin(a) + 24; return P(`M${X} ${Y}Q${f(X + l * .55 * Math.cos(a))} ${f(Y + l * .75 * Math.sin(a) - 8)} ${f(ex)} ${f(ey)}Q${f(X + l * .4 * Math.cos(a))} ${f(Y + l * .4 * Math.sin(a) + 8)} ${X} ${Y}Z`, '#14070C'); }).join(''); };
    b += palm(70, 210, 1) + palm(168, 150, -1) + palm(1440, 230, -1) + palm(1352, 160, 1);
    b += P('M1002 432L1420 402V474L1002 446Z', beam.u);
    const car = P('M0 40Q-2 22 20 20L74 16Q96 -8 128 -8H164Q190 -8 208 18L262 24Q276 26 276 40V48H0Z', '#8C1C33') + P('M86 16Q102 0 128 0H138V17ZM146 0H162Q182 0 196 18L146 17Z', '#F2B24E') + R(0, 36, 276, 3, '#E6B450') + [52, 222].map(x => C(x, 48, 21, '#0A0306') + C(x, 48, 11, '#E6B450') + C(x, 48, 5, '#0A0306')).join('') + C(272, 32, 6, '#FFF3CF') + R(-2, 28, 8, 8, '#F0523C') + P('M20 20Q50 8 74 16L60 24Z', '#A92A43'); b += at(730, 400, 1, car);
    const L = deco('GGSOFT', c15); return b + at(750 - 318, 62, 636 / L.w, L.b);
  },
};

// ================= 16 CHISEL =================
const c16 = { bg: '#DDD6C8', text: '#2D2A28', main: '#A94F30', slate: '#3F4A4F', green: '#5C8A7B', pale: '#F5F0E6', a: '#3F4A4F', gg: '#A94F30' };
const ramp = (c, t) => t < .5 ? mix(mix(c, '#000000', .62), c, t * 2) : mix(c, '#FFF6E4', (t - .5) * 1.36);
const lit = (nx, ny) => .5 + .5 * (nx * -.62 + ny * -.78) * -1; // cut into the stone, so the far walls catch the light
// A V-shaped cut along a line. join: the start runs into another cut.
function facet(pts, w, c, p, { closed = false, join = false } = {}) {
  const n = pts.length, h = w / 2, un = (a, b) => { const l = Math.hypot(b[0] - a[0], b[1] - a[1]); return [(b[0] - a[0]) / l, (b[1] - a[1]) / l]; }, off = (i, s) => { const p0 = pts[(i + n - 1) % n], p1 = pts[i], p2 = pts[(i + 1) % n], a = !closed && i === 0 ? un(p1, p2) : un(p0, p1), b = !closed && i === n - 1 ? un(p0, p1) : un(p1, p2), m = [-(a[1] + b[1]), a[0] + b[0]], l = Math.hypot(...m), k = s * h / ((m[0] * -a[1] + m[1] * a[0]) / l); return [p1[0] + m[0] / l * k, p1[1] + m[1] / l * k]; };
  const q = []; const quad = (P0, nx, ny) => q.push([line(P0, true), p.mono ? c : ramp(c, lit(nx, ny))]);
  let ridge = pts.map(x => x.slice()); const segN = closed ? n : n - 1;
  if (!closed) { const a = un(pts[0], pts[1]), z = un(pts[n - 2], pts[n - 1]); if (!join) ridge[0] = [pts[0][0] + a[0] * h, pts[0][1] + a[1] * h]; ridge[n - 1] = [pts[n - 1][0] - z[0] * h, pts[n - 1][1] - z[1] * h];
    if (!join) quad([off(0, 1), ridge[0], off(0, -1)], -a[0], -a[1]); quad([off(n - 1, 1), ridge[n - 1], off(n - 1, -1)], z[0], z[1]); }
  for (let i = 0; i < segN; i++) { const j = (i + 1) % n, d = un(pts[i], pts[j]); for (const s of [1, -1]) { let a = off(i, s); if (join && i === 0) a = [a[0] + d[0] * h, a[1] + d[1] * h]; quad([ridge[i], ridge[j], off(j, s), a], -d[1] * s, d[0] * s); } }
  return q.map(([d, k]) => P(d, k, `stroke="${k}" stroke-width=".5"`)).join('') + (p.mono ? K(line(ridge, closed), p.bg, 1.8) : ''); }
const FW = 24, CUTS = {
  G: [96, (c, p) => facet([[84, 34], [84, 28], [68, 12], [28, 12], [12, 28], [12, 72], [28, 88], [68, 88], [84, 72], [84, 54], [50, 54]], FW, c, p)],
  S: [86, (c, p) => facet([[74, 36], [74, 24], [62, 12], [24, 12], [12, 24], [12, 38], [24, 50], [62, 50], [74, 62], [74, 76], [62, 88], [24, 88], [12, 76], [12, 64]], FW, c, p)],
  O: [96, (c, p) => facet([[28, 12], [68, 12], [84, 28], [84, 72], [68, 88], [28, 88], [12, 72], [12, 28]], FW, c, p, { closed: true })],
  F: [78, (c, p) => facet([[76, 12], [12, 12], [12, 100]], FW, c, p) + facet([[12, 54], [66, 54]], FW, c, p, { join: true })],
  T: [86, (c, p) => facet([[0, 12], [86, 12]], FW, c, p) + facet([[43, 12], [43, 100]], FW, c, p, { join: true })],
};
const chisel = (word, p) => { let x = 0, b = ''; for (const l of word) { b += at(x, 0, 1, CUTS[l][1](l === 'G' ? p.gg : p.a, p)); x += CUTS[l][0] + 12; } return { w: x - 12, h: 100, b }; };
export const sixteen = {
  n: 16, name: 'Chisel', idea: 'Cut into the wall with a V-shaped blade, light from the upper left. No undo. From ggsculpt, SHINY and ggdice.',
  H: 'Wordsmith-Bold', T: 'OldOrchard-Regular', C: c16, light: '#F5F0E6', inkOn: '#2D2A28', dark: '#3F4A4F', paperOn: '#F5F0E6',
  pal: [['sandstone', '#DDD6C8', 'background'], ['basalt', '#2D2A28', 'text'], ['terracotta', '#A94F30', 'main'], ['slate', '#3F4A4F', 'support'], ['copper', '#5C8A7B', 'accent'], ['marble', '#F5F0E6', 'support']],
  say: 'Measure twice. The stone remembers everything.', tool: 'sculpt', game: 'Shiny', toolSize: 66, gameSize: 62, gamePanel: { bg: '#A94F30', text: '#FFFFFF' },
  logo: p => chisel('GGSOFT', p), gg: p => chisel('GG', p), panel: { bg: '#F5F0E6', text: '#2D2A28', C: c16 },
  icon: s => R(0, 0, 160, 160, c16.main) + at(21, 19, 1.22, s > 20 ? CUTS.G[1]('#DDD0B8', c16) : K('M84 34V28L68 12H28L12 28V72L28 88H68L84 72V54H50', c16.pale, 24)),
  banner: () => {
    const r = rng(8), wall = grad([[0, '#E9E3D6'], [1, '#C9C0AF']], .6, 1), sh = shadow(9, 9, 7, '#2D2014', .45); let b = wall.d + sh.d + R(0, 0, 1500, 500, wall.u);
    for (let j = 0; j < 4; j++) for (let i = 0; i < 8; i++) { const x = i * 214 - (j % 2) * 107 - 20, y = j * 104 - 8; b += R(x, y, 212, 102, mix('#DDD6C8', r() < .5 ? '#F5F0E6' : '#C6BBA8', r() * .45)) + R(x, y, 212, 2, '#F8F4EA') + R(x, y, 2, 102, '#F8F4EA') + R(x, y + 101, 214, 3, '#A89D8A') + R(x + 211, y, 3, 102, '#A89D8A'); }
    b += range(420, () => C(r() * 1500, r() * 404, .6 + r() * 1.5, r() < .5 ? '#B4A995' : '#F5F0E6', 'opacity=".7"')).join('');
    const L = chisel('GGSOFT', c16), s = 800 / L.w; b += at(74, 118, s, `<g transform="translate(1.5 1.5)">${chisel('GGSOFT', { mono: true, bg: '#FBF8F0', a: '#FBF8F0', gg: '#FBF8F0' }).b}</g>` + L.b);
    b += R(0, 404, 1500, 96, '#B9AE9B') + R(0, 404, 1500, 7, '#F1EBDD') + R(0, 446, 1500, 54, '#8F8471') + R(0, 446, 1500, 4, '#6F6555');
    // solids as lists of facets: corner points and which way each face looks
    const solid = (x, y, k, c, faces) => `<g ${sh.u}>${at(x, y, k, faces.map(([pts, t]) => { const q = ramp(c, t); return P(line(pts, true), q, `stroke="${q}" stroke-width=".6"`); }).join(''))}</g>`;
    const hx = range(6, i => { const a = Math.PI / 3 * i - Math.PI / 2; return [100 * Math.cos(a), 100 * Math.sin(a)]; }), tr = range(3, i => { const a = Math.PI * 2 / 3 * i - Math.PI / 2; return [58 * Math.cos(a), 58 * Math.sin(a)]; });
    const d20 = [[[tr[0], tr[1], tr[2]], .66], [[hx[0], tr[0], hx[5]], .95], [[hx[0], tr[0], hx[1]], .7], [[hx[1], tr[0], tr[1]], .5], [[hx[1], tr[1], hx[2]], .3], [[hx[2], tr[1], hx[3]], .16], [[hx[3], tr[1], tr[2]], .28], [[hx[3], tr[2], hx[4]], .36], [[hx[4], tr[2], hx[5]], .62], [[hx[5], tr[2], tr[0]], .84]];
    const gem = [[[[-46, -60], [-84, -28], [-40, -28]], .95], [[[-46, -60], [-40, -28], [0, -60]], .8], [[[0, -60], [-40, -28], [40, -28]], .98], [[[0, -60], [40, -28], [46, -60]], .6], [[[46, -60], [40, -28], [84, -28]], .42], [[[-84, -28], [-40, -28], [0, 70]], .62], [[[-40, -28], [40, -28], [0, 70]], .82], [[[40, -28], [84, -28], [0, 70]], .22]];
    const oct = [[[[0, -100], [-62, 6], [-8, 26]], .9], [[[0, -100], [-8, 26], [62, 6]], .5], [[[0, 100], [-62, 6], [-8, 26]], .52], [[[0, 100], [-8, 26], [62, 6]], .16]];
    const pyr = [[[[0, -90], [-80, 40], [18, 62]], .82], [[[0, -90], [18, 62], [80, 26]], .28]], cube = [[[[0, -60], [58, -34], [0, -6], [-58, -34]], .97], [[[-58, -34], [0, -6], [0, 62], [-58, 34]], .62], [[[0, -6], [58, -34], [58, 34], [0, 62]], .24]];
    b += solid(1010, 336, .98, c16.main, d20) + at(1010, 336, 1, T(0, 24, 52, '20', 'Wordsmith-Bold', c16.pale, 'text-anchor="middle"')) + solid(1172, 352, 1.02, c16.green, gem) + solid(1296, 316, 1.12, '#C9973A', oct) + solid(1420, 374, .92, c16.slate, pyr) + solid(912, 392, .62, c16.pale, cube) + solid(1378, 418, .34, c16.main, gem) + solid(1100, 420, .3, '#C9973A', oct.map(x => x));
    // the chisel, lying where it was left
    b += `<g ${sh.u}>${at(300, 428, 1, R(-150, -9, 190, 18, '#8D979B') + R(-150, -9, 190, 7, '#D7DEE0') + P('M-150 -9L-196 -2V4L-150 9Z', '#C3CCCF') + R(40, -14, 14, 28, '#6B4A2A', 3) + R(54, -13, 120, 26, '#A8713C', 12) + R(58, -10, 110, 7, '#D29A5C', 4))}</g>` + `<g ${sh.u}>${at(600, 420, 1, R(-70, -8, 170, 16, '#A8713C', 6) + R(-70, -6, 170, 5, '#D29A5C', 3) + P(poly([[92, -32, 6], [168, -38, 6], [168, 38, 6], [92, 32, 6]]), '#8A5A2D') + R(98, -30, 64, 14, '#B57F48', 4))}</g>`;
    return b + range(30, () => { const x = 120 + r() * 700, s = 2 + r() * 6; return P(`M${f(x)} ${f(406 + r() * 26)}l${f(s)} ${f(-s)}l${f(s)} ${f(s * .8)}l${f(-s)} ${f(s * .6)}Z`, r() < .5 ? '#F1EBDD' : '#9A8F7C'); }).join('');
  },
};
