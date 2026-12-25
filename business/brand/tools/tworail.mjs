// The plate with two lines in the GG instead of three, four ways to split them. Top left inner corners of SOFT are sharp.
import { join } from 'node:path';
import { pathToFileURL } from 'node:url';
import { INK, PAPER, RED, BLUE, GREEN, OCHRE, BRICK, rect, at } from './round4.mjs';
import { word } from './round5.mjs';
import { plateD, icon, PW, PH } from './plate.mjs';

export default function (shot, root) {
  const W = 1800, H = 1660, u = pathToFileURL(join(root, '../../fonts/ttf/17-clean-sans/CornerOffice-Bold.ttf')).href, t = (x, y, s) => `<text x="${x}" y="${y}" font-size="20">${s}</text>`;
  const d = word(262, 20, 'left', 0), logo = (p, s, n) => `<path fill-rule="evenodd" d="${plateD(n)}" fill="${p}"/><path fill-rule="evenodd" d="${d}" fill="${s}"/>`;
  let b = '';
  [['1  LINES AND GAP THE SAME', 'even'], ['2  FAT LINES, THIN GAP', 'fat'], ['3  THIN LINES, WIDE GAP', 'thin'], ['4  HEAVY OUTSIDE, THIN INSIDE', 'heavy']].forEach(([s, n], k) => {
    const x = 50 + k % 2 * 880, y = 50 + (k >> 1) * 400;
    b += rect(x, y, 820, 4, INK) + t(x, y + 38, s) + at(x, y + 60, 820 / PW, logo(INK, INK, n));
    let q = x; for (const w of [240, 140, 90]) { b += at(q, y + 262, w / PW, logo(INK, INK, n)); q += w + 34; }
    q = x + 612; for (const w of [96, 48, 32]) { b += at(q, y + 262, w / 140, icon(RED, n)); q += w + 16; }
  });
  b += rect(50, 850, 1700, 4, INK) + t(50, 888, 'NOW, THREE LINES') + at(50, 910, 420 / PW, logo(INK, INK, 3)) + t(510, 888, 'NUMBER 1') + at(510, 910, 420 / PW, logo(INK, INK, 'even')) + t(970, 888, 'NUMBER 2') + at(970, 910, 420 / PW, logo(INK, INK, 'fat'));
  [[PAPER, RED, INK], [RED, PAPER, PAPER], [BLUE, OCHRE, PAPER], [INK, BRICK, PAPER], [OCHRE, INK, INK], [GREEN, PAPER, PAPER]].forEach(([bg, p, s], n) => {
    const X = n % 3 * 600, Y = 1040 + Math.floor(n / 3) * 310; b += rect(X, Y, 601, 311, bg) + at(X + 50, Y + 155 - PH * 250 / PW, 500 / PW, logo(p, s, 'even')); });
  shot(`<style>@font-face{font-family:CO;src:url("${u}")}body{margin:0}svg{display:block}text{font-family:CO;fill:${INK}}</style><svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}">${rect(0, 0, W, H, PAPER)}${b}</svg>`, W, H, join(root, 'ggsoft-two-lines.png'));
}
