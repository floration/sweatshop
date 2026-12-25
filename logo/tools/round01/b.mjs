// Concepts 5 to 8: Pocket, Quicksilver, Building Blocks, Type Plate
import { f, R, C, E, P, K, T, at, fit, poly, box, ringD, arc, bez, line, vstroke, clip, grad, radial, shadow, segs, dist, smin, grid, contour, rng, noise, range, mix } from '../lib.mjs';

// ================= 5 POCKET =================
const c5 = { bg: '#C3CF9B', text: '#16261B', main: '#16261B', mid: '#4E6E3F', soft: '#8DA566', accent: '#C2321F', a: '#16261B' };
const O5 = ['..########..', '.##########.', '############', '####....####', '####....####', '####....####', '####....####', '####....####', '####....####', '####....####', '############', '.##########.', '..########..'];
const PIX = {
  G: ['..########..', '.##########.', '############', '####....####', '####........', '####........', '####..######', '####..######', '####....####', '####....####', '############', '.##########.', '..########..'], O: O5,
  S: ['..########..', '.##########.', '############', '####....####', '#####.......', '##########..', '.##########.', '..##########', '.......#####', '####....####', '############', '.##########.', '..########..'],
  F: ['############', '############', '############', '####........', '####........', '##########..', '##########..', '##########..', '####........', '####........', '####........', '####........', '####........'],
  T: ['############', '############', '############', ...Array(10).fill('....####....')],
};
const runs = (g, c, px = 1) => { let d = ''; g.forEach((row, y) => { for (let x = 0; x < row.length;) { if (!row[x]) { x++; continue; } let e = x; while (row[e]) e++; d += `M${x * px} ${y * px}h${(e - x) * px}v${px}h${-(e - x) * px}z`; x = e; } }); return P(d, c, 'shape-rendering="crispEdges"'); };
const pocket = (word, p, sh = !p.mono) => { const w = word.length * 14 + 1, h = 16, ink = range(h, () => Array(w).fill(0)), sha = range(h, () => Array(w).fill(0));
  [...word].forEach((l, i) => PIX[l].forEach((r, y) => [...r].forEach((q, x) => { if (q === '#') { ink[y][i * 14 + x] = 1; } })));
  if (sh) for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) if (!ink[y][x] && ink[y - 2]?.[x - 2] && (x + y) % 2) sha[y][x] = 1;
  return { w: (sh ? w : w - 3) * 6, h: (sh ? h : 13) * 6, b: runs(sha, p.mid, 6) + runs(ink, p.a, 6) }; };
const SPR = {
  mole: ['.....######...', '...##########.', '..############', '..###..####..#', '..############', 'oo############', 'oo.##########.', '...##########.', '..############', '.###.######.##', '.##..######..#', '.....##..##...', '....###..###..'],
  man: ['..#####..', '.#ooooo#.', '.#o#o#o#.', '.#ooooo#.', '..#####..', '.#######.', '#.#####.#', '#.#####.#', '..##.##..', '..##.##..', '.###.###.'],
  house: ['.......##.......', '..##.######.....', '..##########....', '..############..', '.##############.', '################', '..#oooooooooo#..', '..#o##oo####o#..', '..#o##oo#oo#o#..', '..#oooo.#oo#o#..', '..#ooooo#o##o#..', '..############..'],
  bat: ['#...#.#...#', '##..###..##', '###########', '.#########.', '..#.###.#..', '.....#.....'],
  gem: ['.#####.', '#oo#oo#', '#######', '.#o#o#.', '..###..', '...#...'],
  skull: ['.######.', '########', '#oo##oo#', '#oo##oo#', '########', '.##o###.', '.#o#o##.'],
};
export const five = {
  n: 5, name: 'Pocket', idea: 'Two colors and a dot pattern on a small green screen that fits in a coat. From moles, ascii, LINK and zeggle.',
  H: 'HiScore-Regular', T: 'InsertCoin-Regular', caps: true, C: c5, light: '#C3CF9B', inkOn: '#16261B', dark: '#16261B', paperOn: '#C3CF9B',
  pal: [['screen', '#C3CF9B', 'background'], ['pixel', '#16261B', 'text, main'], ['shade', '#4E6E3F', 'support'], ['haze', '#8DA566', 'support'], ['power', '#C2321F', 'accent']],
  say: 'Low battery. Save your game now.', tool: 'paint', game: 'MOLES', toolSize: 64, gameSize: 62, ggGap: 9,
  logo: p => pocket('GGSOFT', p), gg: p => pocket('GG', p, false),
  icon: () => R(0, 0, 160, 160, c5.a) + at(20, 20, 1, runs(PIX.G.map(r => [...r].map(q => q === '#' ? 1 : 0)), c5.bg, 10)) + R(140, 140, 10, 10, c5.accent),
  banner: () => { // a 300 x 100 picture, 5 real pixels per pixel, four tones: 0 light .. 3 dark
    const W = 300, H = 100, B = [0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5], g = range(H, () => Array(W).fill(0)), r = rng(12), red = [];
    const put = (x, y, t) => { x = Math.round(x); y = Math.round(y); if (x >= 0 && y >= 0 && x < W && y < H) g[y][x] = t; }, tone = (x, y, v) => { const t = Math.max(0, Math.min(2.999, v)), k = Math.floor(t); return k + ((t - k) * 16 > B[(y % 4) * 4 + x % 4] ? 1 : 0); };
    const far = x => 44 + 9 * Math.sin(x / 23) + 6 * Math.sin(x / 9.3 + 1) - 14 * Math.exp(-(((x - 232) / 26) ** 2)), near = x => 60 + 3.5 * Math.sin(x / 31 + 2) + 1.5 * Math.sin(x / 11);
    for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
      let v = .95 - y / 48; const dm = Math.hypot(x - 262, y - 17); if (dm < 11) v = Math.hypot(x - 267, y - 14) < 10 ? 1.2 : 0; else if (dm < 13) v = 0;
      if (y > far(x)) v = 1.05 + (y - far(x)) / 26; if (y > near(x)) v = y < near(x) + 2 ? 3 : 2.75 - .5 * noise(x / 7, y / 5) - (Math.abs(noise(x / 26, y / 9) - .5) < .03 ? .7 : 0);
      g[y][x] = tone(x, y, v);
    }
    const dig = (pts, w) => { for (let i = 0; i < pts.length - 1; i++) { const [a, b] = pts[i], [c, d] = pts[i + 1], n = 60; for (let k = 0; k <= n; k++) { const x = a + (c - a) * k / n, y = b + (d - b) * k / n, q = w + noise(k / 5, i * 9) * 1.6; for (let j = -5; j <= 5; j++) for (let e = -5; e <= 5; e++) { const s = Math.hypot(j, e); if (y + j > near(x + e) + 1 || i === 0) { if (s <= q) put(x + e, y + j, 0); else if (s <= q + 1 && g[Math.round(y + j)]?.[Math.round(x + e)] !== 0) put(x + e, y + j, 3); } } } } };
    dig([[206, 58], [204, 70], [186, 78], [160, 76], [140, 84], [112, 82]], 4); dig([[186, 78], [196, 90], [232, 91], [262, 84]], 4); dig([[112, 82], [84, 90], [40, 88]], 3.4);
    const spr = (n, x, y, flip) => SPR[n].forEach((row, j) => [...row].forEach((q, i) => { if (q !== '.') put(x + (flip ? row.length - 1 - i : i), y + j, q === '#' ? 3 : 0); }));
    spr('mole', 146, 71); spr('skull', 48, 85); spr('gem', 254, 81); spr('gem', 236, 88); spr('bat', 214, 86); spr('house', 222, 47); spr('man', 262, 48); spr('bat', 236, 12); spr('bat', 216, 24);
    for (const [x, h] of [[8, 15], [20, 11], [284, 17], [252, 11], [208, 9]]) { const y = Math.round(near(x)); for (let j = 0; j < h; j++) { const w = Math.floor((j % 5) * .8 + j * .22); for (let i = -w; i <= w; i++) put(x + i, y - h + j - 2, (i > 0 || j % 5 > 3) ? 3 : 2); } put(x, y - 2, 3); put(x, y - 1, 3); put(x, y, 3); }
    const word = 'GGSOFT', k = 2; [...word].forEach((l, i) => PIX[l].forEach((row, y) => [...row].forEach((q, x) => { if (q === '#') for (let a = 0; a < k; a++) for (let b = 0; b < k; b++) { const X = 18 + (i * 14 + x) * k + a, Y = 13 + y * k + b; for (const [u, v] of [[-1, 0], [1, 0], [0, -1], [0, 1], [-2, 0], [2, 0], [0, 2], [0, -2], [1, 1], [-1, 1], [1, -1], [-1, -1]]) if (g[Y + v][X + u] < 9) g[Y + v][X + u] = 0; } })));
    [...word].forEach((l, i) => PIX[l].forEach((row, y) => [...row].forEach((q, x) => { if (q === '#') for (let a = 0; a < k; a++) for (let b = 0; b < k; b++) g[13 + y * k + b][18 + (i * 14 + x) * k + a] = 13; })));
    const T4 = [c5.bg, c5.soft, c5.mid, c5.a]; let b = R(0, 0, 1500, 500, T4[0]);
    for (const t of [1, 2, 3]) b += runs(g.map(row => row.map(v => (v > 9 ? 3 : v) === t ? 1 : 0)), T4[t], 5);
    return b + R(1465, 25, 10, 10, c5.accent);
  },
};

// ================= 6 QUICKSILVER =================
const c6 = { bg: '#0B0D12', text: '#E9EEF4', main: '#C9D2DC', ice: '#8FD0FF', dye: '#E8467F', steel: '#5B6675' };
const g6 = x => [arc(x + 32, 46, 24, 26, -38, -338, 30), [[x + 56, 24], [x + 56, 100]], arc(x + 32, 98, 24, 24, 0, 146, 20)];
const G6 = x => [arc(x + 42, 50, 36, 38, -44, -352, 40), [[x + 78, 54], [x + 50, 54]]];
const let6 = { G: { w: 92, l: G6 }, s: { w: 62, l: x => [bez([[x + 50, 36], [x + 42, 20], [x + 8, 22], [x + 10, 40], [x + 12, 58], [x + 54, 50], [x + 52, 71], [x + 50, 92], [x + 12, 92], [x + 7, 76]], 14)] }, o: { w: 72, l: x => [arc(x + 33, 56, 26, 31, 0, 360, 40)] },
  f: { w: 46, l: x => [[...arc(x + 38, 24, 18, 18, -62, -180, 14), [x + 20, 88]], [[x + 4, 42], [x + 40, 42]]] }, t: { w: 48, l: x => [[[x + 20, 14], [x + 20, 72], ...arc(x + 36, 72, 16, 16, 180, 62, 10)], [[x + 4, 42], [x + 40, 42]]] } };
// distance to the liquid: letters flow together where they come close
function liquid(word, drops = [], r = 12.5, k = 17) { let x = 14; const parts = []; for (const l of word) { parts.push([x, segs(let6[l].l(x))]); x += let6[l].w; }
  return { w: x + 10, fn: (X, Y) => { let d = 60; for (const [, S] of parts) d = smin(d, dist(S, X, Y) - r, k * .55); for (const [a, b, q] of drops) d = smin(d, Math.hypot(X - a, Y - b) - q, k); return d; } }; }
const chrome = (G, h, p, S = 1) => { // several outlines, each one deeper into the drop
  const d = contour(G, 0); if (p.mono) return P(d, p.a);
  const g1 = grad([[0, '#F7FAFD'], [.3, '#AEBAC8'], [.47, '#39424F'], [.55, '#10141B'], [.6, '#6E7C8D'], [.8, '#DDE5EE'], [1, '#77869A']]), g2 = grad([[0, '#FFFFFF'], [.34, '#C6D0DC'], [.47, '#4A5564'], [.53, '#161B23'], [.6, '#93A1B2'], [.84, '#F4F8FC'], [1, '#A9B7C7']]);
  return g1.d + g2.d + P(d, g1.u) + P(contour(G, -2.6 * S), '#1A202A') + P(contour(G, -4.2 * S), g2.u) + clip(d, `<g transform="translate(0 ${-3 * S})">${P(contour(G, -9 * S), '#FFFFFF', 'opacity=".5"')}</g>`) + K(contour(G, -.6 * S), c6.ice, 1.1 * S, 'opacity=".75"'); };
let q6; const quick = () => q6 ||= (() => { const l = liquid('GGsoft'); return { w: l.w, G: grid(l.fn, -12, -12, l.w + 12, 118, 1.3) }; })();
let q6g; const quickGG = () => q6g ||= (() => { const l = liquid('GG'); return { w: l.w, G: grid(l.fn, -12, -12, l.w + 12, 118, 1.3) }; })();
let q6i; const quickI = () => q6i ||= (() => { const l = liquid('G', [], 15, 10); return grid(l.fn, -20, -20, 130, 130, 1.2); })();
export const six = {
  n: 6, name: 'Quicksilver', idea: 'Letters poured out of mercury that run together where they touch. From LIQUIDUS, GLOBULAR and BIGBOX.',
  H: 'NebulaSoft-Bold', T: 'Plainspoken-Regular', C: c6, light: '#E9EEF4', inkOn: '#0B0D12', dark: '#0B0D12', paperOn: '#E9EEF4',
  pal: [['void', '#0B0D12', 'background'], ['silver', '#E9EEF4', 'text'], ['mercury', '#C9D2DC', 'main'], ['steel', '#5B6675', 'support'], ['ice', '#8FD0FF', 'support'], ['dye', '#E8467F', 'accent']],
  say: 'Tilt the board and let the metal find its way down.', tool: 'shaders', game: 'Liquidus', abc: 20, ggScale: 1.18, toolSize: 52, gameSize: 58,
  logo: p => ({ w: quick().w, h: 120, b: at(0, 10, 1, chrome(quick().G, 106, p)) }), gg: p => ({ w: quickGG().w - 6, h: 102, b: chrome(quickGG().G, 102, p) }), panel: { bg: '#1D222B', text: '#E9EEF4', C: c6 }, gamePanel: { bg: '#8FD0FF', text: '#0B0D12' },
  icon: s => { const g = radial([[0, '#2C3646'], [1, '#0B0D12']]); return R(0, 0, 160, 160, '#0B0D12') + g.d + R(0, 0, 160, 160, g.u) + at(14, 14, 1.3, s > 40 ? chrome(quickI(), 106, c6) : P(contour(quickI(), 0), '#E9EEF4')); },
  banner: () => {
    let b = R(0, 0, 1500, 500, '#0B0D12'); const fl = grad([[0, '#8E9AA8'], [.55, '#CBD3DC'], [1, '#6B7685']]);
    // the tray: brushed tiles in perspective, glowing edge
    const X = (u, v) => 750 + (u - .5) * (1500 + 900 * v), Y = v => 60 + 440 * v ** .9, q = (u0, v0, u1, v1) => line([[X(u0, v0), Y(v0)], [X(u1, v0), Y(v0)], [X(u1, v1), Y(v1)], [X(u0, v1), Y(v1)]], true);
    const sky = radial([[0, '#1C4FA8'], [1, '#0B0D12']]); b += sky.d + E(750, 60, 900, 160, sky.u) + fl.d + P(q(.03, .08, .97, 1.05), fl.u) + range(13, i => K(`M${f(X(.03 + i * .0783, .08))} ${f(Y(.08))}L${f(X(.03 + i * .0783, 1.05))} ${f(Y(1.05))}`, '#4C5664', 1.6)).join('') + range(7, i => K(`M${f(X(.03, .08 + i * .16))} ${f(Y(.08 + i * .16))}L${f(X(.97, .08 + i * .16))} ${f(Y(.08 + i * .16))}`, '#4C5664', 1.6)).join('');
    b += P(line([[X(0, .02), Y(.02) - 34], [X(1, .02), Y(.02) - 34], [X(1, .02), Y(.08)], [X(0, .02), Y(.08)]], true), '#171B23') + K(`M${f(X(.03, .08))} ${f(Y(.08))}H${f(X(.97, .08))}`, c6.ice, 3) + K(`M${f(X(0, .02))} ${f(Y(.02) - 30)}H${f(X(1, .02))}`, c6.ice, 2);
    const s = 1.95, l = liquid('GGsoft'), o = 235, blobs = [[60, 84, 13], [-24, 30, 26], [-62, 74, 15], [556, 40, 30], [600, 86, 14], [520, 112, 9], [-40, 122, 20], [292, 134, 10], [180, 128, 14], [430, 128, 17], [204, 120, 8]];
    const fn = (x, y) => { let d = l.fn(x, y); for (const [a, c, r] of blobs) d = smin(d, Math.hypot((x - a) * .86, (y - c) * 1.12) - r, 10); return d; }, G = grid(fn, -110, -18, 650, 160, 1.7);
    const sh = shadow(0, 10, 10, '#0B0D12', .75); b += sh.d + `<g ${sh.u}>${at(o, 148, s, P(contour(G, 0), '#0B0D12'))}</g>` + at(o, 148, s, chrome(G, 150, c6));
    const pink = grid((x, y) => smin(smin(Math.hypot((x - 90) * .8, y - 60) - 34, Math.hypot(x - 150, y - 74) - 18, 16), Math.hypot(x - 186, y - 52) - 9, 14), 0, 0, 220, 130, 1.6), gp = grad([[0, '#FFC2D6'], [.4, '#E8467F'], [.55, '#6B1236'], [.7, '#E8467F'], [1, '#FF9DBE']]);
    b += sh.d + gp.d + at(1236, 356, 1.15, `<g ${sh.u}>${P(contour(pink, 0), '#6B1236')}</g>` + P(contour(pink, -3), gp.u) + clip(contour(pink, 0), at(0, -5, 1, P(contour(pink, -17), '#fff', 'opacity=".55"'))));
    return b;
  },
};

// ================= 7 BUILDING BLOCKS =================
const c7 = { bg: '#FBF3E2', text: '#26211C', main: '#D63A2B', blue: '#2A5DB0', yellow: '#F2B52B', green: '#3C9156', wood: '#D8A66C', r: '#D63A2B', b: '#2A5DB0', y: '#F2B52B', g: '#3C9156', k: '#26211C', hole: '#FBF3E2' };
const arch = (w, h, t) => `M0 0H${w}V0H${w}V${t}H${h / 2}A${h / 2 - t} ${h / 2 - t} 0 0 0 ${h / 2} ${h - t}H${w}V${h}H${h / 2}A${h / 2} ${h / 2} 0 0 1 ${h / 2} 0Z`;
const BLK = {
  G: (p, a, b) => ({ w: 92, b: P(`M88 0H50A50 50 0 0 0 50 100H50V72H50A22 22 0 0 1 50 28H88Z`, a) + R(54, 48, 38, 52, b) }),
  S: p => ({ w: 80, b: P('M78 0H29A29 29 0 0 0 29 58H49V36H31A7 7 0 0 1 31 22H78Z', p.y) + P('M2 100H51A29 29 0 0 0 51 42H31V64H49A7 7 0 0 1 49 78H2Z', p.g) + (p.mono ? '' : P('M31 42H49V58H31Z', '#1F5C36')) }),
  O: p => ({ w: 100, b: P(ringD(50, 50, 50) + ringD(50, 50, 20), p.r) }),
  F: p => ({ w: 74, b: R(0, 0, 28, 100, p.b) + R(31, 0, 43, 28, p.y) + P('M31 38H42A16 16 0 0 1 42 70H31Z', p.r) }),
  T: p => ({ w: 88, b: P('M0 28A44 32 0 0 1 88 28Z', p.g) + P('M30 31H58V100H30Z', p.r) }),
};
const blocks = (word, p) => { let x = 0, b = '', n = 0; for (const l of word) { const o = l === 'G' ? (n++ ? BLK.G(p, p.b, p.y) : BLK.G(p, p.k, p.r)) : BLK[l](p); b += at(x, 0, 1, o.b); x += o.w + 11; } return { w: x - 11, h: 100, b }; };
export const seven = {
  n: 7, name: 'Building Blocks', idea: 'Six letters from a box of wooden blocks. Take them apart and build something else. From SOKOBANBAN, blockoban and KARAMATI.',
  H: 'LongWeekend-Bold', T: 'LifeSim-Regular', C: c7, light: '#FBF3E2', inkOn: '#26211C', dark: '#26211C', paperOn: '#FBF3E2',
  pal: [['maple', '#FBF3E2', 'background'], ['black', '#26211C', 'text'], ['red', '#D63A2B', 'main'], ['blue', '#2A5DB0', 'accent'], ['yellow', '#F2B52B', 'support'], ['green', '#3C9156', 'support']],
  say: 'Push the crate. Now push the crate from the inside.', tool: 'dice', game: 'SOKOBANBAN', abc: 21, toolSize: 66, gameSize: 44,
  panel: { bg: '#FFFFFF', text: '#26211C', C: c7 }, gamePanel: { bg: '#2A5DB0', text: '#FFFFFF' },
  logo: p => blocks('GGSOFT', p), gg: p => blocks('GG', p),
  icon: () => R(0, 0, 160, 160, c7.y) + at(32, 29, 1.02, BLK.G(c7, c7.k, c7.r).b),
  banner: () => {
    const side = (x, y, w, h, c, d = 16) => P(`M${x} ${y}l${d} ${-d}h${w}l${-d} ${d}Z`, mix(c, '#ffffff', .35)) + P(`M${x + w} ${y}l${d} ${-d}v${h}l${-d} ${d}Z`, mix(c, '#000000', .28)) + R(x, y, w, h, c);
    const face = (x, y, s, c) => side(x, y, s, s, c, s * .16) + C(x + s * .32, y + s * .42, s * .12, '#fff') + C(x + s * .68, y + s * .42, s * .12, '#fff') + C(x + s * .35, y + s * .44, s * .06, c7.k) + C(x + s * .71, y + s * .44, s * .06, c7.k) + K(`M${x + s * .34} ${y + s * .68}Q${x + s * .5} ${y + s * .82} ${x + s * .66} ${y + s * .68}`, c7.k, s * .045, 'stroke-linecap="round"');
    const bridge = (x, y, w, h, c) => { const d = 16, r = w * .3; return P(`M${x} ${y}l${d} ${-d}h${w}l${-d} ${d}Z`, mix(c, '#ffffff', .35)) + P(`M${x + w} ${y}l${d} ${-d}v${h}l${-d} ${d}Z`, mix(c, '#000000', .28)) + P(`M${x + w / 2 - r} ${y + h}V${y + h - r * .6}A${r} ${r} 0 0 1 ${x + w / 2 + r} ${y + h - r * .6}V${y + h}Z`, mix(c, '#000000', .5)) + P(`M${x} ${y}h${w}v${h}h${-(w / 2 - r)}v${-r * .6}a${r} ${r} 0 0 0 ${-2 * r} 0v${r * .6}h${-(w / 2 - r)}Z`, c); };
    let b = R(0, 0, 1500, 500, '#BFDDE8') + R(0, 420, 1500, 80, c7.wood) + range(6, i => K(`M0 ${428 + i * 14}Q${300 + i * 90} ${420 + i * 15} 760 ${430 + i * 14}T1500 ${426 + i * 14}`, '#B98349', 1.6)).join('') + R(0, 420, 1500, 4, '#A87340');
    b += at(70, 292, 1.28, blocks('GGSOFT', { ...c7, hole: '#BFDDE8' }).b);
    b += '<g transform="translate(0 16)">' + side(96, 236, 330, 40, c7.wood) + side(140, 156, 80, 64, c7.g) + P('M242 220l58 -84l58 84Z', c7.r) + P('M300 136l58 84l16 -14l-52 -78Z', mix(c7.r, '#000000', .3)) + C(188, 104, 36, c7.y) + C(176, 92, 9, '#fff', 'opacity=".7"');
    b += side(470, 240, 78, 36, c7.b) + '</g>';
    // the tower
    b += side(860, 336, 84, 84, c7.b) + bridge(960, 320, 190, 100, c7.r) + side(1166, 336, 84, 84, c7.g) + side(840, 284, 250, 36, c7.y) + side(1108, 270, 142, 50, c7.wood) + face(1000, 158, 110, c7.r) + bridge(870, 188, 112, 80, c7.g) + side(1140, 172, 60, 84, c7.b) + P('M1130 156l48 -70l48 70Z', c7.y) + P('M1178 86l48 70l14 -14l-44 -66Z', mix(c7.y, '#000000', .25));
    b += side(884, 108, 66, 64, c7.y) + P('M1000 142h128l-14 -16h-100Z', 'none') + side(1022, 88, 72, 50, c7.wood) + C(1056, 40, 32, c7.b) + C(1046, 30, 8, '#fff', 'opacity=".7"');
    b += face(1330, 322, 98, c7.y) + at(1452, 398, 1, P('M-24 22L4 -30L30 22Z', c7.g), 16) + at(1300, 250, 1, R(-22, -22, 44, 44, c7.r), 28) + K('M1346 226q26 -18 32 -48M1386 246q28 -12 42 -38', c7.k, 5, 'stroke-linecap="round"');
    return b;
  },
};

// ================= 8 TYPE PLATE =================
const c8 = { bg: '#15503E', text: '#F3EAD0', main: '#D9AE4F', cream: '#F3EAD0', dark: '#0C2E24', accent: '#C63D2B', a: '#F3EAD0', plate: '#0C2E24', gg: '#D9AE4F', hole: '#0C2E24' };
const SLAB = {
  G: { w: 106, d: poly([[30, 0], [70, 0, 6], [80, 8], [80, 0], [102, 0], [102, 40], [78, 40], [74, 30, 8], [64, 23, 4], [44, 23, 14], [29, 38, 14], [29, 62, 14], [44, 78, 14], [68, 78, 4], [76, 70], [76, 68], [58, 68], [58, 48], [106, 48], [106, 68], [102, 68], [102, 100], [84, 100], [80, 92], [70, 100, 6], [30, 100, 30], [0, 70, 30], [0, 30, 30]].map((q, i) => i ? q : [30, 0, 30])) },
  S: { w: 92, d: poly([[26, 0, 24], [60, 0, 6], [68, 7], [68, 0], [88, 0], [88, 36], [66, 36], [62, 26, 6], [54, 21, 4], [34, 21, 8], [28, 28, 7], [34, 38, 8], [66, 38, 26], [92, 60, 22], [92, 78, 20], [70, 100, 24], [34, 100, 6], [24, 92], [24, 100], [3, 100], [3, 62], [26, 62], [30, 73, 6], [40, 79, 4], [58, 79, 7], [64, 71, 7], [58, 61, 7], [28, 61, 26], [2, 42, 20], [2, 20, 18]]) },
  O: { w: 106, d: poly(box(0, 0, 106, 100, 36)) + poly(box(30, 23, 46, 54, 17)) },
  F: { w: 88, d: poly([[0, 0], [88, 0], [88, 35], [71, 35], [66, 22], [42, 22], [42, 41], [50, 41], [52, 35], [64, 35], [64, 69], [52, 69], [50, 62], [42, 62], [42, 80], [56, 80], [56, 100], [0, 100], [0, 80], [13, 80], [13, 20], [0, 20]]) },
  T: { w: 98, d: poly([[0, 0], [98, 0], [98, 38], [77, 38], [71, 22], [64, 22], [64, 80], [79, 80], [79, 100], [19, 100], [19, 80], [34, 80], [34, 22], [27, 22], [21, 38], [0, 38]]) },
};
const slab = (word, c) => { let x = 0, b = ''; for (const l of word) { b += at(x, 0, 1, P(SLAB[l].d, c)); x += SLAB[l].w + 9; } return { w: x - 9, h: 100, b }; };
const ticket = (x, y, w, h, r) => `M${x + r} ${y}H${x + w - r}A${r} ${r} 0 0 0 ${x + w} ${y + r}V${y + h - r}A${r} ${r} 0 0 0 ${x + w - r} ${y + h}H${x + r}A${r} ${r} 0 0 0 ${x} ${y + h - r}V${y + r}A${r} ${r} 0 0 0 ${x + r} ${y}Z`;
const screw = (x, y, r, c, d, a) => C(x, y, r, c) + at(x, y, 1, R(-r * .78, -r * .15, r * 1.56, r * .3, d), a);
const plateLogo = p => { const g = slab('GG', p.mono ? p.bg : p.plate), s = slab('SOFT', p.a), W = 34 + g.w + 34 + s.w + 34 + 22; return { w: W, h: 168, b: P(ticket(0, 0, W, 168, 20), p.gg) + P(ticket(7, 7, W - 14, 154, 16), p.mono ? p.bg : p.plate) + P(ticket(12, 12, W - 24, 144, 14), p.gg) + P(`M${40 + g.w + 24} 17H${W - 31}A14 14 0 0 0 ${W - 17} 31V137A14 14 0 0 0 ${W - 31} 151H${40 + g.w + 24}Z`, p.mono ? p.bg : p.plate) + at(38, 34, 1, g.b) + at(40 + g.w + 44, 34, 1, s.b) }; };
export const eight = {
  n: 8, name: 'Type Plate', idea: 'The brass plate screwed to the side of a machine that will outlive you. From ggsculpt, gginstruments and Mine It All.',
  H: 'CastIron-Bold', T: 'LedgerLine-Regular', C: c8, light: '#F3EAD0', inkOn: '#0C2E24', dark: '#0C2E24', paperOn: '#F3EAD0',
  pal: [['enamel', '#15503E', 'background'], ['cream', '#F3EAD0', 'text'], ['brass', '#D9AE4F', 'main'], ['shop floor', '#0C2E24', 'support'], ['stop', '#C63D2B', 'accent']],
  say: 'Oil once a year. Keep fingers clear of moving polygons.', tool: 'sculpt', game: 'Mine It All', abc: 19.5, toolSize: 52, gameSize: 50,
  logo: plateLogo, gg: p => slab('GG', p.gg), gamePanel: { bg: '#D9AE4F', text: '#0C2E24' }, panel: { bg: '#0C2E24', text: '#F3EAD0', C: c8 },
  icon: s => R(0, 0, 160, 160, c8.bg) + P(ticket(8, 8, 144, 144, 18), c8.gg) + (s > 40 ? P(ticket(15, 15, 130, 130, 14), c8.plate) + P(ticket(19, 19, 122, 122, 12), c8.gg) : '') + (s > 40 ? at(33, 34, .9, P(SLAB.G.d, c8.plate)) : at(24, 26, 1.07, P(SLAB.G.d, c8.plate))),
  banner: () => {
    const br = grad([[0, '#F0D084'], [.5, '#D0A03F'], [1, '#8E6A22']], 1, 1), en = grad([[0, '#1D6650'], [1, '#0E3B2E']]); let b = br.d + en.d + R(0, 0, 1500, 500, en.u);
    const sh = shadow(0, 5, 5, '#04140F', .65); b += sh.d + range(26, i => screw(29 + i * 57.7, 16, 6, '#0B2A21', '#1D6650', i * 37) + screw(29 + i * 57.7, 484, 6, '#0B2A21', '#1D6650', i * 53)).join('');
    const gauge = (x, y, r, a, label, zone) => `<g ${sh.u}>${C(x, y, r + 13, br.u)}</g>` + C(x, y, r + 3, '#0C2E24') + C(x, y, r, c8.cream) + K(line(arc(x, y, r * .8, r * .8, zone, 40, 20)), c8.accent, r * .1) + range(28, i => { const t = (140 + i * 260 / 27) * Math.PI / 180, q = i % 3 ? .82 : .72; return K(`M${f(x + r * q * Math.cos(t))} ${f(y + r * q * Math.sin(t))}L${f(x + r * .9 * Math.cos(t))} ${f(y + r * .9 * Math.sin(t))}`, c8.dark, i % 3 ? 1.6 : 3.4); }).join('') + T(x, y + r * .62, r * .19, label, 'LedgerLine-Regular', c8.dark, 'text-anchor="middle"') + at(x, y, 1, P(`M${-r * .2} -3.5L${r * .74} -1L${r * .74} 1L${-r * .2} 3.5Z`, c8.accent), a) + C(x, y, r * .1, c8.dark) + P(`M${x - r * .8} ${y - r * .3}A${r * .86} ${r * .86} 0 0 1 ${x + r * .5} ${y - r * .7}A${r * 1.1} ${r * 1.1} 0 0 0 ${x - r * .8} ${y - r * .3}Z`, '#fff', 'opacity=".55"');
    const L = plateLogo({ ...c8, gg: br.u }); b += `<g ${sh.u}>${at(410, 66, 680 / L.w, L.b)}</g>` + [[426, 82], [1074, 82], [426, 218], [1074, 218]].map(([x, y], i) => '').join('');
    b += gauge(204, 170, 118, -62, 'POLYGONS', 10) + gauge(1296, 170, 118, 18, 'COFFEE', -40);
    const tag = (x, w, n, no) => `<g ${sh.u}>${P(ticket(x, 372, w, 76, 9), br.u)}</g>` + P(ticket(x + 4, 376, w - 8, 68, 7), c8.plate) + screw(x + 17, 410, 5, '#D0A03F', c8.dark, no * 40) + screw(x + w - 17, 410, 5, '#D0A03F', c8.dark, no * 70 + 20) + T(x + w / 2, 410, 20, n, 'CastIron-Bold', c8.cream, 'text-anchor="middle"') + T(x + w / 2, 434, 16, 'No. 000' + no, 'LedgerLine-Regular', c8.main, 'text-anchor="middle"');
    b += ['ggsculpt', 'ggcanvas', 'ggtracker', 'ggshaders', 'ggscapes', 'ggtext'].map((n, i) => tag(64 + i * 232, 212, n, i + 1)).join('');
    const knob = (x, y, r, a) => `<g ${sh.u}>${P(poly(range(36, i => { const t = i * Math.PI / 18, q = i % 2 ? r : r * .92; return [x + q * Math.cos(t), y + q * Math.sin(t)]; })), '#0A1F18')}</g>` + C(x, y, r * .72, br.u) + at(x, y, 1, R(-2.5, -r * .7, 5, r * .5, c8.dark), a);
    const lever = (x, on) => `<g ${sh.u}>${R(x - 15, 272, 30, 62, br.u, 6)}</g>` + R(x - 6, 282, 12, 42, c8.dark, 4) + `<g ${sh.u}>${P(on ? `M${x - 5} 304L${x - 9} 270H${x + 9}L${x + 5} 304Z` : `M${x - 5} 300L${x - 9} 336H${x + 9}L${x + 5} 300Z`, '#E8E2D0')}</g>`;
    b += [440, 500, 560].map((x, i) => lever(x, i !== 1)).join('') + knob(650, 303, 31, -50) + knob(736, 303, 31, 30) + knob(822, 303, 31, 110) + [900, 948, 996, 1044].map((x, i) => `<g ${sh.u}>${C(x, 303, 17, br.u)}</g>` + C(x, 303, 12, ['#C63D2B', '#D9AE4F', '#52C08A', '#52C08A'][i]) + C(x - 4, 299, 4, '#fff', 'opacity=".8"')).join('');
    return b;
  },
};
