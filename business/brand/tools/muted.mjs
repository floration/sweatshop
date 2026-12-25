// The plate with one track of the GG muted: toned down or gone, the innermost or the middle one.
import { join } from 'node:path';
import { pathToFileURL } from 'node:url';
import { INK, PAPER, RED, BLUE, GREEN, OCHRE, GRAY, TEAL, BRICK, rect, at } from './round4.mjs';
import { plate, mute, icon, PW, PH } from './plate.mjs';

export default function (shot, root) {
  const W = 1800, H = 1950, u = pathToFileURL(join(root, '../../fonts/ttf/17-clean-sans/CornerOffice-Bold.ttf')).href, t = (x, y, s) => `<text x="${x}" y="${y}" font-size="20">${s}</text>`;
  const V = [['1  INNER TRACK MUTED', 0, .62], ['2  INNER TRACK GONE', 0, 1], ['3  MIDDLE TRACK MUTED', 1, .62], ['4  MIDDLE TRACK GONE', 1, 1]];
  const mark = (p, s, [, k, a]) => a === 1 ? plate(p, s, 3, k) : plate(p, s) + mute(p, k, a);
  const tile = (p, [, k, a]) => a === 1 ? icon(p, 3, k) : icon(p) + mute(p, k, a, [20]);
  let b = '';
  V.forEach((v, n) => { const x = 50 + n % 2 * 880, y = 40 + (n >> 1) * 290; b += rect(x, y, 820, 4, INK) + t(x, y + 40, v[0]) + at(x, y + 70, 820 / PW, mark(INK, INK, v)); });
  b += rect(50, 625, 1700, 4, INK) + t(50, 665, 'SMALLER, AND AS ICONS');
  V.forEach((v, n) => { const x = 50 + n * 435; b += t(x, 720, n + 1) + at(x + 30, 700, 240 / PW, mark(INK, INK, v)) + at(x + 30, 775, 130 / PW, mark(INK, INK, v)) +
    at(x + 290, 700, 100 / 140, tile(RED, v)); });
  // colors: 1 on the first six, 2 on the next three, 3 on the last three
  [[PAPER, RED, INK], [RED, PAPER, PAPER], [BLUE, OCHRE, PAPER], [INK, BRICK, PAPER], [OCHRE, INK, INK], [GREEN, PAPER, PAPER], [PAPER, RED, INK], [BLUE, OCHRE, PAPER], [TEAL, PAPER, PAPER], [PAPER, RED, INK], [BLUE, OCHRE, PAPER], [GRAY, RED, INK]].forEach(([bg, p, s], n) => {
    const v = V[n < 6 ? 0 : n < 9 ? 1 : 2], X = n % 3 * 600, Y = 860 + Math.floor(n / 3) * 272.5; b += rect(X, Y, 601, 273, bg) + `<text x="${X + 24}" y="${Y + 38}" font-size="20" style="fill:${s}">${v[0][0]}</text>` + at(X + 50, Y + 136 - PH * 250 / PW, 500 / PW, mark(p, s, v)); });
  shot(`<style>@font-face{font-family:CO;src:url("${u}")}body{margin:0}svg{display:block}text{font-family:CO;fill:${INK};white-space:pre}</style><svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}">${rect(0, 0, W, H, PAPER)}${b}</svg>`, W, H, join(root, 'ggsoft-muted.png'));
}
