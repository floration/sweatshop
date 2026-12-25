// SOFT with every other rounding stretched: one of its two anchor points sits twice as far from the corner.
import { join } from 'node:path';
import { pathToFileURL } from 'node:url';
import { INK, PAPER, RED, BLUE, GREEN, OCHRE, BRICK, rect, at } from './round4.mjs';
import { plateD, PW, PH } from './plate.mjs';

// the eight roundings from left to right, as letters in a string:
// S upper gap, S lower gap top, S lower gap bottom, O bottom left, O bottom right, O top right, F, T.   . normal, w wide, t tall
const R = { '.': [8, 8], w: [16, 8], t: [8, 16] };
const AT = [[27, 39.5], [63, 60.5], [63, 79], [125, 79], [169, 79], [169, 21], [231, 39.5], [328.5, 21]];

// corners are [x, y] or [x, y, number of the rounding]
const path = (pts, code, ox, oy) => pts.map(([x, y, k], i) => {
  const P = (a, b) => `${+(ox + a).toFixed(2)} ${+(oy + b).toFixed(2)}`, c = i ? 'L' : 'M';
  if (k === undefined) return c + P(x, y);
  const [h, v] = R[code[k]], n = pts.length, go = ([a, b]) => a === x ? [x, y + Math.sign(b - y) * v] : [x + Math.sign(a - x) * h, y];
  const p = pts[(i + n - 1) % n], q = pts[(i + 1) % n], sweep = (x - p[0]) * (q[1] - y) - (y - p[1]) * (q[0] - x) > 0 ? 1 : 0;
  return `${c}${P(...go(p))}A${h} ${v} 0 0 ${sweep} ${P(...go(q))}`;
}).join('') + 'Z';
const word = (code, x, y) => [
  [[0, 0], [90, 0], [90, 21], [27, 21], [27, 39.5, 0], [90, 39.5], [90, 100], [0, 100], [0, 79], [63, 79, 2], [63, 60.5, 1], [0, 60.5]],
  [[98, 0], [196, 0], [196, 100], [98, 100]], [[125, 21], [125, 79, 3], [169, 79, 4], [169, 21, 5]],
  [[204, 0], [288, 0], [288, 21], [231, 21], [231, 39.5, 6], [280, 39.5], [280, 60.5], [231, 60.5], [231, 100], [204, 100]],
  [[296, 0], [388, 0], [388, 21], [355.5, 21], [355.5, 100], [328.5, 100], [328.5, 21, 7], [296, 21]],
].map(p => path(p, code, x, y)).join('');

const V = [
  ['1', 'WIDE, STARTING WITH THE FIRST', 'w.w.w.w.'],
  ['2', 'WIDE, STARTING WITH THE SECOND', '.w.w.w.w'],
  ['3', 'WIDE AND TALL IN TURN, FIRST', 't.w.t.w.'],
  ['4', 'WIDE AND TALL IN TURN, SECOND', '.w.t.t.w'],
  ['5', 'TALL WHERE IT FITS', 't.w.t.t.'],
  ['6', 'PLACED BY EYE, ONE OR TWO PER LETTER', 'ww..w..w'],
];

export default function (shot, root) {
  const W = 1800, H = 1660, u = pathToFileURL(join(root, '../../fonts/ttf/17-clean-sans/CornerOffice-Bold.ttf')).href, t = (x, y, s) => `<text x="${x}" y="${y}" font-size="20">${s}</text>`;
  const logo = (code, p, s) => `<path fill-rule="evenodd" d="${plateD()}" fill="${p}"/><path fill-rule="evenodd" d="${word(code, 262, 20)}" fill="${s}"/>`;
  let b = '';
  V.forEach(([n, name, code], i) => { const x = 50 + i % 2 * 880, y = 40 + (i >> 1) * 340;
    b += rect(x, y, 820, 4, INK) + t(x, y + 40, n) + t(x + 36, y + 40, name) + at(x, y + 110, 820 / PW, logo(code, INK, INK));
    // small key: the stretched corners in red
    b += at(x + 820 - 388 * .5, y + 28, .5, `<path fill-rule="evenodd" d="${word(code, 0, 0)}" fill="#A9A595"/>` + AT.map((q, k) => code[k] === '.' ? '' : `<circle cx="${q[0]}" cy="${q[1]}" r="9" fill="${RED}"/>`).join('')); });
  [[PAPER, RED, INK], [RED, PAPER, PAPER], [BLUE, OCHRE, PAPER], [INK, BRICK, PAPER], [OCHRE, INK, INK], [GREEN, PAPER, PAPER]].forEach(([bg, p, s], n) => {
    const X = n % 3 * 600, Y = 1060 + Math.floor(n / 3) * 300; b += rect(X, Y, 601, 301, bg) + `<text x="${X + 24}" y="${Y + 40}" font-size="20" style="fill:${s}">${n + 1}</text>` + at(X + 50, Y + 150 - PH * 250 / PW, 500 / PW, logo(V[n][2], p, s)); });
  shot(`<style>@font-face{font-family:CO;src:url("${u}")}body{margin:0}svg{display:block}text{font-family:CO;fill:${INK}}</style><svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}">${rect(0, 0, W, H, PAPER)}${b}</svg>`, W, H, join(root, 'ggsoft-bevel.png'));
}
