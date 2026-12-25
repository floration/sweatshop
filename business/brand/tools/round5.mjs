// Round 5: B5 again, with the rounded inner corners of its S on the O, F and T too. The T gets them on one side only.
import { join } from 'node:path';
import { pathToFileURL } from 'node:url';
import { poly } from './shapes.mjs';
import { INK, PAPER, RED, BLUE, GREEN, OCHRE, GRAY, TEAL, BRICK, rect, at, nest, R3, R2, i, tail, G } from './round4.mjs';

// B5 proportions: uprights 27, bars 21, inner corner 8
const V = 27, H = 21, r = 8, m0 = 39.5, m1 = 60.5, b = 79;
// q is the radius of the top left inner corners
const S = (x, y = 0, q = r) => poly([[0, 0], [90, 0], [90, H], [V, H, q], [V, m0, r], [90, m0], [90, 100], [0, 100], [0, b], [90 - V, b, r], [90 - V, m1, r], [0, m1]], x, y);
const O = (x, y = 0, q = r) => poly([[0, 0], [98, 0], [98, 100], [0, 100]], x, y) + poly([[V, H, q], [V, b, r], [98 - V, b, r], [98 - V, H, r]], x, y);
const F = (x, y = 0, q = r) => poly([[0, 0], [84, 0], [84, H], [V, H, q], [V, m0, r], [76, m0], [76, m1], [V, m1, q], [V, 100], [0, 100]], x, y);
const T = (x, side, y = 0) => poly([[0, 0], [92, 0], [92, H], [59.5, H, side === 'right' ? r : 0], [59.5, 100], [32.5, 100], [32.5, H, side === 'left' ? r : 0], [0, H]], x, y);
const SW = 388, GW = 208;
const soft = (x, y, k, c, side) => at(x, y, k, `<path d="${S(0) + O(98) + F(204) + T(296, side)}" fill="${c}"/>`);

const plain = (side, ws = R3) => (g, s, bg) => ({ w: GW + 8 + SW, h: 100, b: nest(G(0) + G(108), g, bg, ws) + soft(GW + 8, 0, 1, s, side) });
const over = side => (g, s, bg) => { const k = .64, X = GW + 10, W = X + SW * k; return { w: W, h: 100, b: nest(G(0) + `M${W} ${i}H${108 + i}${tail(108)}`, g, bg, R3) + soft(X, 36, k, s, side) }; };
const stack = side => (g, s, bg) => { const z = GW / SW; return { w: GW, h: 108 + 100 * z, b: nest(G(0) + G(108), g, bg, R3) + soft(0, 108, z, s, side) }; };
const plate = side => (g, s, bg) => { const m = GW + 36, W = m + SW + 36; return { w: W, h: 144, b: rect(0, 0, W, 144, g) + rect(m, 6, W - m - 6, 132, bg) + at(18, 22, 1, nest(G(0) + G(108), bg, g, R3)) + soft(m + 15, 22, 1, s, side) }; };

export { soft, plain, over, stack, plate };
// SOFT as one path, moved to x, y
export const word = (x, y, side, q) => S(x, y, q) + O(x + 98, y, q) + F(x + 204, y, q) + T(x + 296, side, y);

export default function (shot, root) {
  const W = 1800, M = 50, u = pathToFileURL(join(root, '../../fonts/ttf/17-clean-sans/CornerOffice-Bold.ttf')).href;
  const fit = (o, x, y, w, h) => { const s = Math.min(w / o.w, h / o.h); return at(x + (w - o.w * s) / 2, y + (h - o.h * s) / 2, s, o.b); };
  const label = (x, y, w, n, t) => rect(x, y, w, 4, INK) + `<text x="${x}" y="${y + 42}" font-size="28">${n}</text><text x="${x + 50}" y="${y + 41}" font-size="19">${t}</text>`;
  let d = label(M, 40, W - 2 * M, 1, 'T rounded on the right') + fit(plain('right')(INK, INK, PAPER), M + 60, 112, W - 2 * M - 120, 262);
  d += label(M, 424, W - 2 * M, 2, 'T rounded on the left') + fit(plain('left')(INK, INK, PAPER), M + 60, 496, W - 2 * M - 120, 262);
  [['Two fat rails', plain('right', R2)], ['Rails over the word', over('right')], ['Stacked', stack('right')], ['Plate', plate('right')]].forEach(([t, f], n) => {
    const x = M + (n % 2) * 880, y = 808 + (n >> 1) * 270; d += label(x, y, 820, n + 3, t) + fit(f(INK, INK, PAPER), x + 50, y + 66, 720, 172); });
  const y0 = 1366, tw = 600, th = 270;
  [[plain('right'), RED, PAPER, PAPER], [plain('right'), PAPER, RED, INK], [plain('right'), BLUE, OCHRE, PAPER], [plain('right'), OCHRE, INK, INK], [plain('right'), GREEN, PAPER, PAPER], [plain('right'), INK, BRICK, PAPER],
    [over('right'), BLUE, OCHRE, PAPER], [stack('right'), TEAL, PAPER, PAPER], [plate('right'), GRAY, RED, INK]].forEach(([f, bg, g, s], n) => {
    const x = (n % 3) * tw, y = y0 + Math.floor(n / 3) * th; d += rect(x, y, tw + 1, th + 1, bg) + fit(f(g, s, bg), x + 50, y + 42, tw - 100, th - 84); });
  const HH = y0 + 3 * th;
  shot(`<style>@font-face{font-family:CO;src:url("${u}")}body{margin:0}svg{display:block}text{font-family:CO}</style><svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${HH}" fill="${INK}">${rect(0, 0, W, HH, PAPER)}${d}</svg>`, W, HH, join(root, 'ggsoft-round5.png'));
}
