// The plate with every top left inner corner of SOFT sharp, next to the version with all of them round.
import { join } from 'node:path';
import { pathToFileURL } from 'node:url';
import { INK, PAPER, RED, BLUE, GREEN, OCHRE, GRAY, BRICK, rect, at } from './round4.mjs';
import { word } from './round5.mjs';
import { plate, plateD, PW, PH } from './plate.mjs';

export default function (shot, root) {
  const W = 1800, H = 1420, u = pathToFileURL(join(root, '../../fonts/ttf/17-clean-sans/CornerOffice-Bold.ttf')).href, t = (x, y, s) => `<text x="${x}" y="${y}" font-size="20">${s}</text>`;
  const d = word(262, 20, 'left', 0), sharp = (p, s) => `<path fill-rule="evenodd" d="${plateD()}" fill="${p}"/><path fill-rule="evenodd" d="${d}" fill="${s}"/>`;
  let b = at(100, 70, 1600 / PW, sharp(INK, INK));
  b += rect(50, 480, 820, 4, INK) + t(50, 520, 'NEW, TOP LEFT SHARP') + at(50, 545, 820 / PW, sharp(INK, INK));
  b += rect(930, 480, 820, 4, INK) + t(930, 520, 'BEFORE, ALL ROUND') + at(930, 545, 820 / PW, plate(INK, INK));
  [[PAPER, RED, INK], [RED, PAPER, PAPER], [BLUE, OCHRE, PAPER], [INK, BRICK, PAPER], [OCHRE, INK, INK], [GREEN, PAPER, PAPER]].forEach(([bg, p, s], n) => {
    const X = n % 3 * 600, Y = 780 + Math.floor(n / 3) * 320; b += rect(X, Y, 601, 321, bg) + at(X + 50, Y + 160 - PH * 250 / PW, 500 / PW, sharp(p, s)); });
  shot(`<style>@font-face{font-family:CO;src:url("${u}")}body{margin:0}svg{display:block}text{font-family:CO;fill:${INK}}</style><svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}">${rect(0, 0, W, H, PAPER)}${b}</svg>`, W, H, join(root, 'ggsoft-sharp.png'));
}
